#ifndef SIM_APPLICATION_PROJECTION_ENGINE_HPP
#define SIM_APPLICATION_PROJECTION_ENGINE_HPP
#include <limits>
#include <map>
#include <memory>
#include <sim/application/ProjectionStatistics.hpp>
#include <sim/presentation/PresentedValue.hpp>
#include <sim/state/ContributionStore.hpp>
#include <stdexcept>
#include <thread>
#include <tuple>

namespace sim::application::detail
{
template <class Observation> struct ProjectionContribution
{
  state::ContributionReference<Observation> reference;
  std::shared_ptr<const presentation::ValueOrigin> origin;
};

// Gleiche Politik für jedes Standardfeld: verfügbar vor Priorität; bei
// Gleichstand entscheidet ein stabiler Schlüssel statt der Empfangsreihenfolge.
template <class Observation>
bool prefer(const ProjectionContribution<Observation>& left, const ProjectionContribution<Observation>& right)
{
  if (left.reference.source_available != right.reference.source_available)
  {
    return left.reference.source_available;
  }
  if (left.reference.priority != right.reference.priority)
  {
    return left.reference.priority > right.reference.priority;
  }
  const auto& a = left.reference.observation->source_object;
  const auto& b = right.reference.observation->source_object;
  return std::tie(a.source.value, a.object_id) < std::tie(b.source.value, b.object_id);
}

template <class Observation, class Payload, class T>
presentation::PresentedValue<T> select_field(const std::vector<ProjectionContribution<Observation>>& contributions,
                                             Payload Observation::* payload,
                                             std::optional<T> Payload::* field)
{
  // Ein optional<bool> mit false ist ebenfalls ein vorhandener Feldbeitrag.
  const ProjectionContribution<Observation>* selected = nullptr;
  for (const auto& candidate : contributions)
  {
    if ((candidate.reference.observation->*payload).*field && (selected == nullptr || prefer(candidate, *selected)))
    {
      selected = &candidate;
    }
  }
  if (selected == nullptr)
  {
    return {};
  }
  return {
    (selected->reference.observation->*payload).*field,
    selected->reference.source_available ? presentation::ValueState::Available : presentation::ValueState::Stale,
    selected->origin,
  };
}

// Schema liefert die erzeugten typisierten Operationen, keine Laufzeit-Map mit
// ungeprüften Feldnamen. Dieser Motor enthält keine Kenntnis einzelner Felder.
template <class Schema> class ProjectionEngine
{
public:
  using Observation = typename Schema::Observation;
  using View = typename Schema::View;
  using Sink = typename Schema::Sink;

  ProjectionEngine(std::string run, std::shared_ptr<Sink> receiver)
    : run_(run)
    , store_(std::move(run))
    , sink_(std::move(receiver))
  {
    if (!sink_)
    {
      throw std::invalid_argument("Präsentationssenke darf nicht leer sein.");
    }
  }

  ProjectionEngine(const ProjectionEngine&) = delete;
  ProjectionEngine& operator=(const ProjectionEngine&) = delete;
  ProjectionEngine(ProjectionEngine&&) = delete;
  ProjectionEngine& operator=(ProjectionEngine&&) = delete;
  ~ProjectionEngine() = default;

  void register_entity(const types::EntityId& entity, const std::string& label)
  {
    require_mutation();
    if (entity.value.empty() || label.empty())
    {
      throw std::invalid_argument("Entität braucht eigene ID und Anzeigenamen.");
    }
    const auto existing = views_.find(entity.value);
    if (existing != views_.end())
    {
      if (existing->second.label != label)
      {
        throw std::invalid_argument("Entität bereits mit anderem Anzeigenamen registriert.");
      }
      return;
    }
    View view{};
    view.entity = entity;
    view.run = run_;
    view.label = label;
    view.revision = 1;
    views_.emplace(entity.value, view);
    notify({std::move(view)});
  }

  void begin_source(const types::SourceId& source, types::SourceEpoch epoch)
  {
    require_mutation();
    refresh(store_.begin_source(source, epoch));
  }

  void bind_object(const types::SourceObjectKey& key, const types::EntityId& entity, int priority)
  {
    require_mutation();
    if (views_.count(entity.value) == 0)
    {
      throw std::invalid_argument("Quellenobjekt braucht eine ausdrücklich registrierte EntityId.");
    }
    store_.bind_object(key, entity, priority);
  }

  void disconnect_source(const types::SourceId& source, types::SourceEpoch epoch)
  {
    require_mutation();
    refresh(store_.disconnect_source(source, epoch));
  }

  void remove_object(const types::SourceObjectKey& key)
  {
    require_mutation();
    refresh(store_.remove_object(key));
  }

  [[nodiscard]] types::ObservationResult on_observation(Observation observation)
  {
    require_mutation();
    const auto result = store_.update(std::move(observation));
    if (result.affected)
    {
      refresh({*result.affected});
    }
    return result.result;
  }

  [[nodiscard]] std::vector<View> snapshot() const
  {
    require_owner();
    std::vector<View> result;
    result.reserve(views_.size());
    for (const auto& entry : views_)
    {
      result.push_back(entry.second);
    }
    return result;
  }

  [[nodiscard]] ProjectionStatistics statistics() const
  {
    require_owner();
    return statistics_;
  }

private:
  void require_owner() const
  {
    if (thread_ != std::this_thread::get_id())
    {
      throw std::logic_error("Datenkern muss aus seinem Anwendungsthread aufgerufen werden.");
    }
  }

  void require_mutation() const
  {
    require_owner();
    if (notifying_)
    {
      throw std::logic_error("Keine reentrante Änderung aus einer Präsentationsbenachrichtigung.");
    }
  }

  void refresh(const std::vector<types::EntityId>& affected)
  {
    std::vector<View> changes;
    for (const auto& entity : affected)
    {
      auto& previous = views_.at(entity.value);
      const auto selection = store_.references(entity);
      statistics_.contributions_read += selection.bindings_examined;
      ++statistics_.entities_projected;
      std::vector<ProjectionContribution<Observation>> inputs;
      inputs.reserve(selection.values.size());
      for (const auto& reference : selection.values)
      {
        const auto& observation = *reference.observation;
        auto origin = std::make_shared<const presentation::ValueOrigin>(
          presentation::ValueOrigin{observation.source_object.source, observation.observed_at});
        inputs.push_back({reference, std::move(origin)});
      }
      // Die erzeugte Projektion übernimmt Werte in eine eigene Ansicht. Nur die
      // unveränderliche Herkunft wird geteilt; keine Store-Referenz entkommt.
      auto next = Schema::project(previous, inputs);
      if (Schema::same_content(next, previous))
      {
        continue;
      }
      if (next.revision == std::numeric_limits<std::uint64_t>::max())
      {
        throw std::overflow_error("Präsentationsrevision ausgeschöpft.");
      }
      ++next.revision;
      previous = next;
      changes.push_back(std::move(next));
    }
    notify(std::move(changes));
  }

  void notify(std::vector<View> changes)
  {
    // Alle betroffenen Ansichten sind vor dem Callback aktualisiert.
    notifying_ = true;
    for (auto& change : changes)
    {
      Schema::notify(*sink_, std::move(change));
    }
    notifying_ = false;
  }

  std::thread::id thread_ = std::this_thread::get_id();
  std::string run_;
  state::ContributionStore<Observation, typename Schema::Rules> store_;
  std::shared_ptr<Sink> sink_;
  std::map<std::string, View> views_;
  ProjectionStatistics statistics_;
  bool notifying_ = false;
};
} // namespace sim::application::detail
#endif
