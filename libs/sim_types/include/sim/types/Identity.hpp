#ifndef SIM_TYPES_IDENTITY_HPP
#define SIM_TYPES_IDENTITY_HPP
#include <cstdint>
#include <string>

namespace sim::types
{
struct EntityId
{
  std::string value;
};

// Eigene Identität im Kontext eines Laufs; keine Bus-/Quellenbindung.
struct EntityRef
{
  std::string run;
  EntityId entity;
};

inline bool operator==(const EntityRef& left, const EntityRef& right)
{
  return left.run == right.run && left.entity.value == right.entity.value;
}

struct SimulationTime
{
  std::string run;
  // Vergangene Simulationszeit innerhalb genau dieses Laufs, keine UTC-Zeit.
  std::int64_t elapsed_ms{};
};
} // namespace sim::types
#endif
