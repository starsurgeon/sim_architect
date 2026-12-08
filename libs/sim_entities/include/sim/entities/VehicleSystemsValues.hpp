// Erzeugt aus dem eigenen Schema. Änderungen in schemas/ pflegen.
#ifndef SIM_GENERATED_VEHICLESYSTEMSVALUES_HPP
#define SIM_GENERATED_VEHICLESYSTEMSVALUES_HPP
#include <cstdint>
#include <optional>
#include <sim/types/FieldRules.hpp>
#include <string>

namespace sim::entities
{
using types::GeoPosition;
enum class GearPosition : std::uint8_t
{
  Up,
  Down,
  Moving,
};

// Eigene Fachwerte. Die Rolle legt fest, was ein fehlender Wert bedeutet.
struct VehicleSystemsState
{
  //
  std::optional<bool> navigation_lights_on;
  //
  std::optional<GearPosition> gear_position;
  // kg
  std::optional<double> fuel_mass_kg;
  //
  std::optional<std::string> radio_callsign;
  //
  std::optional<std::int64_t> crew_count;
};

} // namespace sim::entities
#endif
