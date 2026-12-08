// Erzeugt aus dem eigenen Schema. Änderungen in schemas/ pflegen.
#ifndef SIM_GENERATED_VEHICLESYSTEMSRULES_HPP
#define SIM_GENERATED_VEHICLESYSTEMSRULES_HPP
#include <array>
#include <sim/entities/VehicleSystems.hpp>

namespace sim::entities
{
struct VehicleSystemsRules
{
  static constexpr std::array<types::FieldDescription, 5> FIELDS{
    {
      {
        "navigation_lights_on",
        "boolean",
        "",
      },
      {
        "gear_position",
        "GearPosition",
        "",
      },
      {
        "fuel_mass_kg",
        "real",
        "kg",
      },
      {
        "radio_callsign",
        "text",
        "",
      },
      {
        "crew_count",
        "integer",
        "",
      },
    },
  };

  static bool valid_gear_position(GearPosition value) noexcept
  {
    switch (value)
    {
    case GearPosition::Up:
    case GearPosition::Down:
    case GearPosition::Moving:
      return true;
    default:
      return false;
    }
  }

  template <class Visitor> static void visit_values(VehicleSystemsState& value, Visitor visit)
  {
    visit("navigation_lights_on", value.navigation_lights_on);
    visit("gear_position", value.gear_position);
    visit("fuel_mass_kg", value.fuel_mass_kg);
    visit("radio_callsign", value.radio_callsign);
    visit("crew_count", value.crew_count);
  }

  static bool valid_values([[maybe_unused]] const VehicleSystemsState& value) noexcept
  {
    if (value.gear_position && (!valid_gear_position(*value.gear_position)))
    {
      return false;
    }
    if (value.fuel_mass_kg && (!types::finite_real(*value.fuel_mass_kg) || *value.fuel_mass_kg < 0.0))
    {
      return false;
    }
    if (value.radio_callsign && (value.radio_callsign->size() > 32))
    {
      return false;
    }
    if (value.crew_count && (*value.crew_count < 0LL || *value.crew_count > 1000LL))
    {
      return false;
    }
    return true;
  }

  static bool valid(const VehicleSystemsObservation& observation) noexcept
  {
    return valid_values(observation.systems);
  }
};
} // namespace sim::entities
#endif
