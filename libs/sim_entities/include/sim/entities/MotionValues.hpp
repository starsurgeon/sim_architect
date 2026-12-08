// Erzeugt aus dem eigenen Schema. Änderungen in schemas/ pflegen.
#ifndef SIM_GENERATED_MOTIONVALUES_HPP
#define SIM_GENERATED_MOTIONVALUES_HPP
#include <cstdint>
#include <optional>
#include <sim/types/FieldRules.hpp>
#include <string>

namespace sim::entities
{
using types::GeoPosition;

// Eigene Fachwerte. Die Rolle legt fest, was ein fehlender Wert bedeutet.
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

} // namespace sim::entities
#endif
