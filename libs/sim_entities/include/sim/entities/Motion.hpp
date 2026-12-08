// Erzeugt aus dem eigenen Schema. Änderungen in schemas/ pflegen.
#ifndef SIM_GENERATED_MOTION_HPP
#define SIM_GENERATED_MOTION_HPP
#include <cstdint>
#include <sim/entities/MotionValues.hpp>
#include <sim/types/Observation.hpp>
#include <sim/types/ObservationResult.hpp>

namespace sim::entities
{
using types::ObservationResult;

// Vollständiger Quellenlesestand, kein Delta; fehlend zieht den Feldbeitrag zurück.
struct MotionObservation
{
  types::SourceObjectKey source_object;
  std::uint64_t sequence{};
  types::SimulationTime observed_at;
  MotionState motion;
};

class IMotionObservationSink
{
public:
  IMotionObservationSink() = default;
  virtual ~IMotionObservationSink() = default;
  IMotionObservationSink(const IMotionObservationSink&) = delete;
  IMotionObservationSink& operator=(const IMotionObservationSink&) = delete;
  IMotionObservationSink(IMotionObservationSink&&) = delete;
  IMotionObservationSink& operator=(IMotionObservationSink&&) = delete;
  // Synchroner Fachport im Anwendungsthread.
  [[nodiscard]] virtual ObservationResult on_motion(MotionObservation observation) = 0;
};

} // namespace sim::entities
#endif
