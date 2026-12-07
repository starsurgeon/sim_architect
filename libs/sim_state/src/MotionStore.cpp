#include <cmath>
#include <sim/state/MotionStore.hpp>
#include <stdexcept>
#include <utility>

namespace sim::state
{
namespace
{
bool valid(const entities::MotionObservation& value)
{
  const auto& key = value.source_object;
  if (key.source.value.empty() || key.object_id.empty() || key.epoch == 0 || key.generation == 0 ||
      value.sequence == 0 || value.observed_at.run.empty() || value.observed_at.elapsed_ms < 0)
  {
    return false;
  }
  const auto finite = [](const std::optional<double>& field) {
    return !field || std::isfinite(*field);
  };
  const auto& motion = value.motion;
  if (!finite(motion.altitude_msl_m) || !finite(motion.course_over_ground_deg) || !finite(motion.ground_speed_mps))
  {
    return false;
  }
  if (motion.course_over_ground_deg && (*motion.course_over_ground_deg < 0 || *motion.course_over_ground_deg >= 360))
  {
    return false;
  }
  if (motion.ground_speed_mps && *motion.ground_speed_mps < 0)
  {
    return false;
  }
  if (!motion.position_wgs84)
  {
    return true;
  }
  const auto& position = *motion.position_wgs84;
  return std::isfinite(position.latitude_deg) && std::isfinite(position.longitude_deg) &&
         position.latitude_deg >= -90 && position.latitude_deg <= 90 && position.longitude_deg >= -180 &&
         position.longitude_deg <= 180;
}
} // namespace

MotionStore::MotionStore(std::string run)
  : run_(std::move(run))
{
  if (run_.empty())
  {
    throw std::invalid_argument("Simulationslauf darf nicht leer sein.");
  }
}

void MotionStore::begin_source(const types::SourceId& source, types::SourceEpoch epoch)
{
  if (source.value.empty() || epoch == 0)
  {
    throw std::invalid_argument("Quelle braucht eine ID und eine positive Epoch.");
  }
  const auto existing = sources_.find(source.value);
  if (existing != sources_.end())
  {
    if (existing->second.epoch == epoch && existing->second.available)
    {
      return;
    }
    if (epoch <= existing->second.epoch)
    {
      throw std::invalid_argument("Neue Quellensitzung braucht eine höhere Epoch.");
    }
  }
  // Bindungen und Beiträge der früheren Sitzung werden zusammen zurückgezogen.
  // Eine neue Sitzung muss ihre Zuordnungen ausdrücklich erneut herstellen.
  sources_.insert_or_assign(source.value, SourceRecord{epoch, true, {}});
}

MotionStore::SourceRecord& MotionStore::require_source(const types::SourceId& source, types::SourceEpoch epoch)
{
  const auto found = sources_.find(source.value);
  if (found == sources_.end() || found->second.epoch != epoch)
  {
    throw std::invalid_argument("Unbekannte Quelle oder falsche Epoch.");
  }
  return found->second;
}

void MotionStore::bind_object(const types::SourceObjectKey& key, const types::EntityId& entity, int priority)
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
}

MotionStore::ObjectRecord& MotionStore::require_object(const types::SourceObjectKey& key)
{
  auto& source = require_source(key.source, key.epoch);
  const auto found = source.objects.find(key.object_id);
  if (found == source.objects.end() || found->second.generation != key.generation)
  {
    throw std::invalid_argument("Unbekanntes Objekt oder falsche Bindungsgeneration.");
  }
  return found->second;
}

void MotionStore::disconnect_source(const types::SourceId& source, types::SourceEpoch epoch)
{
  // Quellenverlust ist keine bestätigte Objektentfernung: letzte Werte bleiben
  // als veraltet verfügbar und können von verfügbaren anderen Quellen abgelöst werden.
  require_source(source, epoch).available = false;
}

void MotionStore::remove_object(const types::SourceObjectKey& key)
{
  auto& object = require_object(key);
  object.removed = true;
  object.observation.reset();
  // Der Generationseintrag bleibt als Tombstone erhalten, damit eine alte
  // Bindung nach einer erneuten Registrierung nicht wieder aufleben kann.
}

entities::ObservationResult MotionStore::apply(entities::MotionObservation observation)
{
  using Result = entities::ObservationResult;
  if (!valid(observation))
  {
    return Result::InvalidSample;
  }
  if (observation.observed_at.run != run_)
  {
    return Result::WrongRun;
  }
  const auto& key = observation.source_object;
  const auto source = sources_.find(key.source.value);
  if (source == sources_.end())
  {
    return Result::UnknownSource;
  }
  if (source->second.epoch != key.epoch)
  {
    return Result::WrongEpoch;
  }
  if (!source->second.available)
  {
    return Result::SourceUnavailable;
  }
  const auto object = source->second.objects.find(key.object_id);
  if (object == source->second.objects.end() || object->second.removed)
  {
    return Result::UnknownObject;
  }
  if (object->second.generation != key.generation)
  {
    return Result::WrongGeneration;
  }
  const auto& previous = object->second.observation;
  if (previous && observation.sequence <= previous->sequence)
  {
    return Result::OutOfOrder;
  }
  if (previous && observation.observed_at.elapsed_ms < previous->observed_at.elapsed_ms)
  {
    return Result::TimeRegression;
  }
  // Erst nach allen Prüfungen verändern wir den Beitrag. Eine verworfene
  // Nachricht verbraucht weder Sequenz noch Simulationszeit dieser Bindung.
  object->second.observation = std::move(observation);
  return Result::Accepted;
}

std::vector<MotionContribution> MotionStore::contributions(const types::EntityId& entity) const
{
  std::vector<MotionContribution> result;
  for (const auto& source : sources_)
  {
    for (const auto& object : source.second.objects)
    {
      const auto& record = object.second;
      if (!record.removed && record.observation && record.entity.value == entity.value)
      {
        result.push_back({record.entity, record.priority, source.second.available, *record.observation});
      }
    }
  }
  return result;
}
} // namespace sim::state
