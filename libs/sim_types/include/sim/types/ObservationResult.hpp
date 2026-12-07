#ifndef SIM_TYPES_OBSERVATION_RESULT_HPP
#define SIM_TYPES_OBSERVATION_RESULT_HPP
#include <cstdint>

namespace sim::types
{
enum class ObservationResult : std::uint8_t
{
  Accepted,
  InvalidSample,
  WrongRun,
  UnknownSource,
  SourceUnavailable,
  WrongEpoch,
  UnknownObject,
  WrongGeneration,
  OutOfOrder,
  TimeRegression,
};
} // namespace sim::types
#endif
