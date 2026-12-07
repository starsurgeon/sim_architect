#ifndef SIM_APPLICATION_PROJECTION_STATISTICS_HPP
#define SIM_APPLICATION_PROJECTION_STATISTICS_HPP
#include <cstdint>

namespace sim::application
{
// Diagnose des tatsächlich ausgeführten Aufwands, keine Zeitgarantie.
struct ProjectionStatistics
{
  std::uint64_t entities_projected{};
  std::uint64_t contributions_read{};
};
} // namespace sim::application
#endif
