#ifndef SIM_TYPES_OBSERVATION_HPP
#define SIM_TYPES_OBSERVATION_HPP
#include <cstdint>
#include <sim/types/Source.hpp>
#include <string>

namespace sim::types
{
// Fachliche Identität und technische Quellenbindung sind verschiedene Dinge.
// Eine EntityId kann Beiträge mehrerer Quellenobjekte zusammenführen.
struct EntityId
{
  std::string value;
};

// Eine eigene Identität gilt innerhalb eines Simulationslaufs. Gleiche
// EntityIds in anderen Läufen bezeichnen nicht dasselbe Ziel.
struct EntityRef
{
  std::string run;
  EntityId entity;
};

inline bool operator==(const EntityRef& left, const EntityRef& right)
{
  return left.run == right.run && left.entity.value == right.entity.value;
}

struct SourceObjectKey
{
  SourceId source;
  SourceEpoch epoch{};
  std::string object_id;
  // Eine neue Bindung desselben Objektkennzeichens benötigt eine höhere
  // Generation. So kann ein verspäteter Callback keine neue Bindung verändern.
  std::uint64_t generation{};
};

struct SimulationTime
{
  std::string run;
  // Vergangene Simulationszeit innerhalb genau dieses Laufs, keine UTC-Zeit.
  std::int64_t elapsed_ms{};
};
} // namespace sim::types
#endif
