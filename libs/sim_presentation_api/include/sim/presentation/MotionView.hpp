// Erzeugt aus dem eigenen Schema. Änderungen in schemas/ pflegen.
#ifndef SIM_GENERATED_MOTIONVIEW_HPP
#define SIM_GENERATED_MOTIONVIEW_HPP
#include <sim/entities/MotionValues.hpp>
#include <sim/presentation/PresentedValue.hpp>
#include <sim/types/Identity.hpp>
#include <vector>

namespace sim::presentation
{
struct EntityMotionView
{
  types::EntityId entity;
  std::string label;
  std::uint64_t revision{};
  PresentedValue<types::GeoPosition> position_wgs84;
  PresentedValue<double> altitude_msl_m;
  PresentedValue<double> course_over_ground_deg;
  PresentedValue<double> ground_speed_mps;
  std::string run;
};

class IMotionViewReader
{
public:
  IMotionViewReader() = default;
  virtual ~IMotionViewReader() = default;
  IMotionViewReader(const IMotionViewReader&) = delete;
  IMotionViewReader& operator=(const IMotionViewReader&) = delete;
  IMotionViewReader(IMotionViewReader&&) = delete;
  IMotionViewReader& operator=(IMotionViewReader&&) = delete;
  [[nodiscard]] virtual std::vector<EntityMotionView> snapshot() const = 0;
};

class IMotionViewSink
{
public:
  IMotionViewSink() = default;
  virtual ~IMotionViewSink() = default;
  IMotionViewSink(const IMotionViewSink&) = delete;
  IMotionViewSink& operator=(const IMotionViewSink&) = delete;
  IMotionViewSink(IMotionViewSink&&) = delete;
  IMotionViewSink& operator=(IMotionViewSink&&) = delete;
  // Vollständige Ansicht, synchron im Anwendungsthread; Handler darf nicht mutieren.
  virtual void on_motion_view(EntityMotionView view) noexcept = 0;
};

struct MotionViewFields
{
  template <class Visitor> static void visit_observed(const EntityMotionView& value, Visitor visit)
  {
    visit(types::FieldDescription{"position_wgs84", "geo_position", "WGS84 degrees"}, value.position_wgs84);
    visit(types::FieldDescription{"altitude_msl_m", "real", "m MSL"}, value.altitude_msl_m);
    visit(types::FieldDescription{"course_over_ground_deg", "real", "degree true"}, value.course_over_ground_deg);
    visit(types::FieldDescription{"ground_speed_mps", "real", "m/s ground"}, value.ground_speed_mps);
  }

  template <class Visitor> static void visit_planned(const entities::MotionState& value, Visitor visit)
  {
    visit(types::FieldDescription{"position_wgs84", "geo_position", "WGS84 degrees"}, value.position_wgs84);
    visit(types::FieldDescription{"altitude_msl_m", "real", "m MSL"}, value.altitude_msl_m);
    visit(types::FieldDescription{"course_over_ground_deg", "real", "degree true"}, value.course_over_ground_deg);
    visit(types::FieldDescription{"ground_speed_mps", "real", "m/s ground"}, value.ground_speed_mps);
  }
};

} // namespace sim::presentation
#endif
