#include <limits>
#include <map>
#include <sim/application/MotionApplication.hpp>
#include <sim/state/MotionStore.hpp>
#include <stdexcept>
#include <thread>
#include <tuple>
#include <utility>

namespace sim::application
{
namespace
{
bool prefer(const state::MotionContribution& candidate, const state::MotionContribution& selected)
{
  if (candidate.source_available != selected.source_available)
  {
    return candidate.source_available;
  }
  if (candidate.priority != selected.priority)
  {
    return candidate.priority > selected.priority;
  }
  // Kein "neuester Zeitstempel gewinnt" zwischen Quellen: Priorität und ein
  // stabiler Tie-Break machen das Ergebnis unabhängig von der Empfangsreihenfolge.
  const auto& left = candidate.observation.source_object;
  const auto& right = selected.observation.source_object;
  return std::tie(left.source.value, left.object_id) < std::tie(right.source.value, right.object_id);
}

template <class T>
presentation::PresentedValue<T> select_field(const std::vector<state::MotionContribution>& contributions,
                                             std::optional<T> entities::MotionState::* field)
{
  const state::MotionContribution* selected = nullptr;
  for (const auto& contribution : contributions)
  {
    if (contribution.observation.motion.*field && (selected == nullptr || prefer(contribution, *selected)))
    {
      selected = &contribution;
    }
  }
  if (selected == nullptr)
  {
    return {};
  }
  const auto& observation = selected->observation;
  return {
    observation.motion.*field,
    selected->source_available ? presentation::ValueState::Available : presentation::ValueState::Stale,
    presentation::ValueOrigin{observation.source_object.source, observation.observed_at},
  };
}

bool same_content(const presentation::EntityMotionView& left, const presentation::EntityMotionView& right)
{
  return left.entity.value == right.entity.value && left.label == right.label &&
         left.position_wgs84 == right.position_wgs84 && left.altitude_msl_m == right.altitude_msl_m &&
         left.course_over_ground_deg == right.course_over_ground_deg && left.ground_speed_mps == right.ground_speed_mps;
}
} // namespace

struct MotionApplication::Impl
{
  std::thread::id thread = std::this_thread::get_id();
  state::MotionStore store;
  std::shared_ptr<presentation::IMotionViewSink> sink;
  std::map<std::string, presentation::EntityMotionView> views;
  bool notifying = false;

  Impl(std::string run, std::shared_ptr<presentation::IMotionViewSink> receiver)
    : store(std::move(run))
    , sink(std::move(receiver))
  {
    if (!sink)
    {
      throw std::invalid_argument("Präsentationssenke darf nicht leer sein.");
    }
  }

  void require_owner() const
  {
    if (thread != std::this_thread::get_id())
    {
      throw std::logic_error("Datenkern muss aus seinem Anwendungsthread aufgerufen werden.");
    }
  }

  void require_mutation() const
  {
    require_owner();
    if (notifying)
    {
      throw std::logic_error("Keine reentrante Änderung aus einer Präsentationsbenachrichtigung.");
    }
  }

  [[nodiscard]] presentation::EntityMotionView project(const presentation::EntityMotionView& previous) const
  {
    const auto contributions = store.contributions(previous.entity);
    auto next = previous;
    next.position_wgs84 = select_field(contributions, &entities::MotionState::position_wgs84);
    next.altitude_msl_m = select_field(contributions, &entities::MotionState::altitude_msl_m);
    next.course_over_ground_deg = select_field(contributions, &entities::MotionState::course_over_ground_deg);
    next.ground_speed_mps = select_field(contributions, &entities::MotionState::ground_speed_mps);
    return next;
  }

  void publish_changes()
  {
    std::vector<presentation::EntityMotionView> changes;
    for (auto& entry : views)
    {
      auto next = project(entry.second);
      if (same_content(next, entry.second))
      {
        continue;
      }
      if (next.revision == std::numeric_limits<std::uint64_t>::max())
      {
        throw std::overflow_error("Präsentationsrevision ausgeschöpft.");
      }
      ++next.revision;
      entry.second = next;
      changes.push_back(std::move(next));
    }
    // Alle Ansichten sind vor dem Callback aktualisiert. Der noexcept-Vertrag
    // und verschobene eigene Werte verhindern ein Entweichen von Handlerfehlern.
    notifying = true;
    for (auto& change : changes)
    {
      sink->on_motion_view(std::move(change));
    }
    notifying = false;
  }
};

MotionApplication::MotionApplication(std::string run, std::shared_ptr<presentation::IMotionViewSink> sink)
  : impl_(std::make_unique<Impl>(std::move(run), std::move(sink)))
{}

MotionApplication::~MotionApplication() = default;

void MotionApplication::register_entity(const types::EntityId& entity, const std::string& label)
{
  impl_->require_mutation();
  if (entity.value.empty() || label.empty())
  {
    throw std::invalid_argument("Entität braucht eigene ID und Anzeigenamen.");
  }
  const auto existing = impl_->views.find(entity.value);
  if (existing != impl_->views.end())
  {
    if (existing->second.label != label)
    {
      throw std::invalid_argument("Entität bereits mit anderem Anzeigenamen registriert.");
    }
    return;
  }
  presentation::EntityMotionView view{entity, label, 1, {}, {}, {}, {}};
  impl_->views.emplace(entity.value, view);
  impl_->notifying = true;
  impl_->sink->on_motion_view(std::move(view));
  impl_->notifying = false;
}

void MotionApplication::begin_source(const types::SourceId& source, types::SourceEpoch epoch)
{
  impl_->require_mutation();
  impl_->store.begin_source(source, epoch);
  impl_->publish_changes();
}

void MotionApplication::bind_object(const types::SourceObjectKey& key, const types::EntityId& entity, int priority)
{
  impl_->require_mutation();
  if (impl_->views.count(entity.value) == 0)
  {
    throw std::invalid_argument("Quellenobjekt braucht eine ausdrücklich registrierte EntityId.");
  }
  impl_->store.bind_object(key, entity, priority);
}

void MotionApplication::disconnect_source(const types::SourceId& source, types::SourceEpoch epoch)
{
  impl_->require_mutation();
  impl_->store.disconnect_source(source, epoch);
  impl_->publish_changes();
}

void MotionApplication::remove_object(const types::SourceObjectKey& key)
{
  impl_->require_mutation();
  impl_->store.remove_object(key);
  impl_->publish_changes();
}

entities::ObservationResult MotionApplication::on_motion(entities::MotionObservation observation)
{
  impl_->require_mutation();
  const auto result = impl_->store.apply(std::move(observation));
  if (result == entities::ObservationResult::Accepted)
  {
    impl_->publish_changes();
  }
  return result;
}

std::vector<presentation::EntityMotionView> MotionApplication::snapshot() const
{
  impl_->require_owner();
  std::vector<presentation::EntityMotionView> result;
  result.reserve(impl_->views.size());
  for (const auto& entry : impl_->views)
  {
    result.push_back(entry.second);
  }
  return result;
}
} // namespace sim::application
