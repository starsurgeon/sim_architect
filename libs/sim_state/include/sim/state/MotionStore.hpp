#ifndef SIM_STATE_MOTION_STORE_HPP
#define SIM_STATE_MOTION_STORE_HPP
#include <map>
#include <optional>
#include <sim/entities/Motion.hpp>
#include <string>
#include <vector>

namespace sim::state
{
struct MotionContribution
{
  types::EntityId entity;
  int priority{};
  bool source_available{};
  entities::MotionObservation observation;
};

// Speichert Quellenbeiträge, ohne Präsentationsansichten oder Qt zu kennen.
// Alle Aufrufe werden von einem Writer serialisiert. Die Anwendungsschicht
// prüft ihren Aufrufthread und entscheidet erst dort über die Feldauswahl.
class MotionStore final
{
public:
  explicit MotionStore(std::string run);
  MotionStore(const MotionStore&) = delete;
  MotionStore& operator=(const MotionStore&) = delete;
  MotionStore(MotionStore&&) = delete;
  MotionStore& operator=(MotionStore&&) = delete;
  ~MotionStore() = default;

  void begin_source(const types::SourceId& source, types::SourceEpoch epoch);
  void bind_object(const types::SourceObjectKey& key, const types::EntityId& entity, int priority);
  void disconnect_source(const types::SourceId& source, types::SourceEpoch epoch);
  void remove_object(const types::SourceObjectKey& key);
  [[nodiscard]] entities::ObservationResult apply(entities::MotionObservation observation);
  [[nodiscard]] std::vector<MotionContribution> contributions(const types::EntityId& entity) const;

private:
  struct ObjectRecord
  {
    std::uint64_t generation{};
    types::EntityId entity;
    int priority{};
    bool removed = false;
    std::optional<entities::MotionObservation> observation;
  };

  struct SourceRecord
  {
    types::SourceEpoch epoch{};
    bool available = true;
    std::map<std::string, ObjectRecord> objects;
  };

  SourceRecord& require_source(const types::SourceId& source, types::SourceEpoch epoch);
  ObjectRecord& require_object(const types::SourceObjectKey& key);
  std::string run_;
  std::map<std::string, SourceRecord> sources_;
};
} // namespace sim::state
#endif
