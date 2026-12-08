#ifndef SIM_TYPES_OBSERVATION_HPP
#define SIM_TYPES_OBSERVATION_HPP
#include <cstdint>
#include <sim/types/Identity.hpp>
#include <sim/types/Source.hpp>
#include <string>

namespace sim::types
{
struct SourceObjectKey
{
  SourceId source;
  SourceEpoch epoch{};
  std::string object_id;
  // Eine neue Bindung desselben Objektkennzeichens benötigt eine höhere
  // Generation. So kann ein verspäteter Callback keine neue Bindung verändern.
  std::uint64_t generation{};
};

} // namespace sim::types
#endif
