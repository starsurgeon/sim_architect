#ifndef SIM_STATE_CONTRIBUTION_STORE_HPP
#define SIM_STATE_CONTRIBUTION_STORE_HPP
#include <map>
#include <optional>
#include <set>
#include <sim/types/Observation.hpp>
#include <sim/types/ObservationResult.hpp>
#include <stdexcept>
#include <utility>
#include <vector>

namespace sim::state
{
template <class Observation> struct Contribution
{
  types::EntityId entity;
  int priority{};
  bool source_available{};
  Observation observation;
};

template <class Observation> struct ContributionReference
{
  int priority{};
  bool source_available{};
  const Observation* observation{};
};

template <class Observation> struct ContributionSelection
{
  std::vector<ContributionReference<Observation>> values;
  std::size_t bindings_examined{};
};

struct ContributionUpdate
{
  types::ObservationResult result;
  std::optional<types::EntityId> affected;
};

// Gemeinsame Quellenmechanik für einen typisierten Zustandsfeed. Rules prüft
// ausschließlich den fachlichen Payload; Metadaten und Lebensdauer sind hier
// einmal implementiert. Wie bisher serialisiert der Aufrufer alle Operationen.
template <class Observation, class Rules> class ContributionStore
{
public:
  explicit ContributionStore(std::string run)
    : run_(std::move(run))
  {
    if (run_.empty())
    {
      throw std::invalid_argument("Simulationslauf darf nicht leer sein.");
    }
  }

  ContributionStore(const ContributionStore&) = delete;
  ContributionStore& operator=(const ContributionStore&) = delete;
  ContributionStore(ContributionStore&&) = delete;
  ContributionStore& operator=(ContributionStore&&) = delete;
  ~ContributionStore() = default;

  std::vector<types::EntityId> begin_source(const types::SourceId& source, types::SourceEpoch epoch)
  {
    if (source.value.empty() || epoch == 0)
    {
      throw std::invalid_argument("Quelle braucht eine ID und eine positive Epoch.");
    }
    const auto existing = sources_.find(source.value);
    if (existing != sources_.end() && existing->second.epoch == epoch && existing->second.available)
    {
      return {};
    }
    if (existing != sources_.end() && epoch <= existing->second.epoch)
    {
      throw std::invalid_argument("Neue Quellensitzung braucht eine höhere Epoch.");
    }
    auto affected = existing == sources_.end() ? std::vector<types::EntityId>{} : entities_of(existing->second);
    if (existing != sources_.end())
    {
      for (const auto& entry : existing->second.objects)
      {
        drop_index(entry.second.entity, source, entry.first);
      }
    }
    sources_.insert_or_assign(source.value, SourceRecord{epoch, true, {}});
    return affected;
  }

  void bind_object(const types::SourceObjectKey& key, const types::EntityId& entity, int priority)
  {
    auto& source = require_source(key.source, key.epoch);
    if (!source.available || key.object_id.empty() || entity.value.empty() || key.generation == 0)
    {
      throw std::invalid_argument("Ungültige Objektbindung.");
    }
    const auto existing = source.objects.find(key.object_id);
    if (existing != source.objects.end())
    {
      const auto& old = existing->second;
      if (!old.removed && old.generation == key.generation && old.entity.value == entity.value &&
          old.priority == priority)
      {
        return;
      }
      if (!old.removed || key.generation <= old.generation)
      {
        throw std::invalid_argument("Aktive Bindung nicht ersetzen; nach Entfernung höhere Generation verwenden.");
      }
    }
    source.objects.insert_or_assign(key.object_id, ObjectRecord{key.generation, entity, priority, false, std::nullopt});
    by_entity_[entity.value].emplace(key.source.value, key.object_id);
  }

  std::vector<types::EntityId> disconnect_source(const types::SourceId& source, types::SourceEpoch epoch)
  {
    auto& record = require_source(source, epoch);
    if (!record.available)
    {
      return {};
    }
    auto affected = entities_of(record);
    record.available = false;
    return affected;
  }

  std::vector<types::EntityId> remove_object(const types::SourceObjectKey& key)
  {
    auto& source = require_source(key.source, key.epoch);
    const auto found = source.objects.find(key.object_id);
    if (found == source.objects.end() || found->second.generation != key.generation)
    {
      throw std::invalid_argument("Unbekanntes Objekt oder falsche Bindungsgeneration.");
    }
    auto& object = found->second;
    const auto affected =
      object.observation ? std::vector<types::EntityId>{object.entity} : std::vector<types::EntityId>{};
    drop_index(object.entity, key.source, key.object_id);
    object.removed = true;
    object.observation.reset(); // Generation als Tombstone erhalten.
    return affected;
  }

  [[nodiscard]] types::ObservationResult apply(Observation observation)
  {
    return update(std::move(observation)).result;
  }

  [[nodiscard]] ContributionUpdate update(Observation observation)
  {
    using Result = types::ObservationResult;
    if (!valid_context(observation) || !Rules::valid(observation))
    {
      return {Result::InvalidSample, {}};
    }
    if (observation.observed_at.run != run_)
    {
      return {Result::WrongRun, {}};
    }
    const auto& key = observation.source_object;
    const auto source = sources_.find(key.source.value);
    if (source == sources_.end())
    {
      return {Result::UnknownSource, {}};
    }
    if (source->second.epoch != key.epoch)
    {
      return {Result::WrongEpoch, {}};
    }
    if (!source->second.available)
    {
      return {Result::SourceUnavailable, {}};
    }
    const auto object = source->second.objects.find(key.object_id);
    if (object == source->second.objects.end() || object->second.removed)
    {
      return {Result::UnknownObject, {}};
    }
    return update_object(object->second, std::move(observation));
  }

  // Kurzlebige Lese-Referenzen nur für die synchrone Projektion. Der
  // Entity-Index verhindert eine Suche durch alle Quellenobjekte der Welt.
  [[nodiscard]] ContributionSelection<Observation> references(const types::EntityId& entity) const
  {
    ContributionSelection<Observation> result;
    const auto bindings = by_entity_.find(entity.value);
    if (bindings == by_entity_.end())
    {
      return result;
    }
    result.bindings_examined = bindings->second.size();
    result.values.reserve(result.bindings_examined);
    for (const auto& key : bindings->second)
    {
      const auto& source = sources_.at(key.first);
      const auto& object = source.objects.at(key.second);
      if (object.observation)
      {
        result.values.push_back({object.priority, source.available, &*object.observation});
      }
    }
    return result;
  }

  [[nodiscard]] std::vector<Contribution<Observation>> contributions(const types::EntityId& entity) const
  {
    std::vector<Contribution<Observation>> result;
    for (const auto& reference : references(entity).values)
    {
      result.push_back({entity, reference.priority, reference.source_available, *reference.observation});
    }
    return result;
  }

private:
  struct ObjectRecord
  {
    std::uint64_t generation{};
    types::EntityId entity;
    int priority{};
    bool removed = false;
    std::optional<Observation> observation;
  };

  struct SourceRecord
  {
    types::SourceEpoch epoch{};
    bool available = true;
    std::map<std::string, ObjectRecord> objects;
  };

  static bool valid_context(const Observation& value)
  {
    const auto& key = value.source_object;
    return !key.source.value.empty() && !key.object_id.empty() && key.epoch != 0 && key.generation != 0 &&
           value.sequence != 0 && !value.observed_at.run.empty() && value.observed_at.elapsed_ms >= 0;
  }

  static ContributionUpdate update_object(ObjectRecord& object, Observation observation)
  {
    using Result = types::ObservationResult;
    if (object.generation != observation.source_object.generation)
    {
      return {Result::WrongGeneration, {}};
    }
    if (object.observation && observation.sequence <= object.observation->sequence)
    {
      return {Result::OutOfOrder, {}};
    }
    if (object.observation && observation.observed_at.elapsed_ms < object.observation->observed_at.elapsed_ms)
    {
      return {Result::TimeRegression, {}};
    }
    object.observation = std::move(observation);
    return {Result::Accepted, object.entity};
  }

  static std::vector<types::EntityId> entities_of(const SourceRecord& source)
  {
    std::set<std::string> ids;
    for (const auto& entry : source.objects)
    {
      if (entry.second.observation)
      {
        ids.insert(entry.second.entity.value);
      }
    }
    std::vector<types::EntityId> result;
    result.reserve(ids.size());
    for (const auto& id : ids)
    {
      result.push_back({id});
    }
    return result;
  }

  SourceRecord& require_source(const types::SourceId& source, types::SourceEpoch epoch)
  {
    const auto found = sources_.find(source.value);
    if (found == sources_.end() || found->second.epoch != epoch)
    {
      throw std::invalid_argument("Unbekannte Quelle oder falsche Epoch.");
    }
    return found->second;
  }

  void drop_index(const types::EntityId& entity, const types::SourceId& source, const std::string& object)
  {
    const auto found = by_entity_.find(entity.value);
    if (found != by_entity_.end())
    {
      found->second.erase({source.value, object});
      if (found->second.empty())
      {
        by_entity_.erase(found);
      }
    }
  }

  std::string run_;
  std::map<std::string, SourceRecord> sources_;
  std::map<std::string, std::set<std::pair<std::string, std::string>>> by_entity_;
};
} // namespace sim::state
#endif
