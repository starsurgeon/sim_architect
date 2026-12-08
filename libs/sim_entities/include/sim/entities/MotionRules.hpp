// Erzeugt aus dem eigenen Schema. Änderungen in schemas/ pflegen.
#ifndef SIM_GENERATED_MOTIONRULES_HPP
#define SIM_GENERATED_MOTIONRULES_HPP
#include <array>
#include <sim/entities/Motion.hpp>

namespace sim::entities
{
struct MotionRules
{
  static constexpr std::array<types::FieldDescription, 4> FIELDS{
    {
      {
        "position_wgs84",
        "geo_position",
        "WGS84 degrees",
      },
      {
        "altitude_msl_m",
        "real",
        "m MSL",
      },
      {
        "course_over_ground_deg",
        "real",
        "degree true",
      },
      {
        "ground_speed_mps",
        "real",
        "m/s ground",
      },
    },
  };

  template <class Visitor> static void visit_values(MotionState& value, Visitor visit)
  {
    visit("position_wgs84", value.position_wgs84);
    visit("altitude_msl_m", value.altitude_msl_m);
    visit("course_over_ground_deg", value.course_over_ground_deg);
    visit("ground_speed_mps", value.ground_speed_mps);
  }

  static bool valid_values([[maybe_unused]] const MotionState& value) noexcept
  {
    if (value.position_wgs84 && (!types::valid_position(*value.position_wgs84)))
    {
      return false;
    }
    if (value.altitude_msl_m && (!types::finite_real(*value.altitude_msl_m)))
    {
      return false;
    }
    if (value.course_over_ground_deg && (!types::finite_real(*value.course_over_ground_deg) ||
                                         *value.course_over_ground_deg < 0.0 || *value.course_over_ground_deg >= 360.0))
    {
      return false;
    }
    if (value.ground_speed_mps && (!types::finite_real(*value.ground_speed_mps) || *value.ground_speed_mps < 0.0))
    {
      return false;
    }
    return true;
  }

  static bool valid(const MotionObservation& observation) noexcept
  {
    return valid_values(observation.motion);
  }
};
} // namespace sim::entities
#endif
