#ifndef SIM_ENTITIES_MOTION_HPP
#define SIM_ENTITIES_MOTION_HPP
#include <cstdint>
#include <optional>
#include <sim/types/Observation.hpp>

namespace sim::entities
{
struct GeoPosition
{
  double latitude_deg{};
  double longitude_deg{};
};

inline bool operator==(const GeoPosition& left, const GeoPosition& right)
{
  return left.latitude_deg == right.latitude_deg && left.longitude_deg == right.longitude_deg;
}

// Vollständiger Bewegungslesestand EINER Quellenbindung, kein Delta.
// Ein fehlender Wert zieht ihren bisherigen Feldbeitrag zurück. Andere
// Quellen dürfen dasselbe Feld weiterhin bereitstellen.
struct MotionState
{
  std::optional<GeoPosition> position_wgs84;
  std::optional<double> altitude_msl_m;
  // Kurs über Grund, geografisch Nord = 0 Grad; kein Heading und kein Magnetkurs.
  std::optional<double> course_over_ground_deg;
  std::optional<double> ground_speed_mps;
};

struct MotionObservation
{
  types::SourceObjectKey source_object;
  // Strikt steigend je (Quelle, Epoch, Objekt, Generation). Dieser Fachfeed
  // besitzt eine andere Sequenz als der technische Status-/Diagnosekanal.
  std::uint64_t sequence{};
  types::SimulationTime observed_at;
  MotionState motion;
};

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

class IMotionObservationSink
{
public:
  IMotionObservationSink() = default;
  virtual ~IMotionObservationSink() = default;
  IMotionObservationSink(const IMotionObservationSink&) = delete;
  IMotionObservationSink& operator=(const IMotionObservationSink&) = delete;
  IMotionObservationSink(IMotionObservationSink&&) = delete;
  IMotionObservationSink& operator=(IMotionObservationSink&&) = delete;
  // Synchroner Fachport im Anwendungsthread. Ein Adapter aus einem anderen
  // Thread benötigt davor eine eingereihte Zustellung eigener Wertnachrichten.
  [[nodiscard]] virtual ObservationResult on_motion(MotionObservation observation) = 0;
};
} // namespace sim::entities
#endif
