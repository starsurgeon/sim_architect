// Erzeugt aus dem eigenen Schema. Änderungen in schemas/ pflegen.
#ifndef SIM_GENERATED_MOTION_HPP
#define SIM_GENERATED_MOTION_HPP
#include <cstdint>
#include <optional>
#include <sim/types/FieldRules.hpp>
#include <sim/types/Observation.hpp>
#include <sim/types/ObservationResult.hpp>
#include <string>

namespace sim::entities
{
using types::GeoPosition;
using types::ObservationResult;

// Vollständiger Quellenlesestand, kein Delta; fehlend zieht den Feldbeitrag zurück.
struct MotionState
{
  // WGS84 degrees
  std::optional<types::GeoPosition> position_wgs84;
  // m MSL
  std::optional<double> altitude_msl_m;
  // degree true
  std::optional<double> course_over_ground_deg;
  // m/s ground
  std::optional<double> ground_speed_mps;
};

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
