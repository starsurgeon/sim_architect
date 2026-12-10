// Erzeugt aus dem eigenen Schema. Änderungen in schemas/ pflegen.
#ifndef SIM_GENERATED_VEHICLESYSTEMSVIEW_HPP
#define SIM_GENERATED_VEHICLESYSTEMSVIEW_HPP
#include <sim/entities/VehicleSystemsValues.hpp>
#include <sim/presentation/PresentedValue.hpp>
#include <sim/types/Identity.hpp>
#include <vector>

namespace sim::presentation
{
struct VehicleSystemsView
{
  types::EntityId entity;
  std::string label;
  std::uint64_t revision{};
  PresentedValue<bool> lights_enabled;
  PresentedValue<entities::GearPosition> landing_gear;
  PresentedValue<double> fuel_kg;
  std::string run;
};

class IVehicleSystemsViewReader
{
public:
  IVehicleSystemsViewReader() = default;
  virtual ~IVehicleSystemsViewReader() = default;
  IVehicleSystemsViewReader(const IVehicleSystemsViewReader&) = delete;
  IVehicleSystemsViewReader& operator=(const IVehicleSystemsViewReader&) = delete;
  IVehicleSystemsViewReader(IVehicleSystemsViewReader&&) = delete;
  IVehicleSystemsViewReader& operator=(IVehicleSystemsViewReader&&) = delete;
  [[nodiscard]] virtual std::vector<VehicleSystemsView> snapshot() const = 0;
};

class IVehicleSystemsViewSink
{
public:
  IVehicleSystemsViewSink() = default;
  virtual ~IVehicleSystemsViewSink() = default;
  IVehicleSystemsViewSink(const IVehicleSystemsViewSink&) = delete;
  IVehicleSystemsViewSink& operator=(const IVehicleSystemsViewSink&) = delete;
  IVehicleSystemsViewSink(IVehicleSystemsViewSink&&) = delete;
  IVehicleSystemsViewSink& operator=(IVehicleSystemsViewSink&&) = delete;
  // Vollständige Ansicht, synchron im Anwendungsthread; Handler darf nicht mutieren.
  virtual void on_vehicle_systems_view(VehicleSystemsView view) noexcept = 0;
};

struct VehicleSystemsViewFields
{
  template <class Visitor> static void visit_observed(const VehicleSystemsView& value, Visitor visit)
  {
    visit(types::FieldDescription{"lights_enabled", "boolean", ""}, value.lights_enabled);
    visit(types::FieldDescription{"landing_gear", "GearPosition", ""}, value.landing_gear);
    visit(types::FieldDescription{"fuel_kg", "real", "kg"}, value.fuel_kg);
  }

  template <class Visitor> static void visit_planned(const entities::VehicleSystemsState& value, Visitor visit)
  {
    visit(types::FieldDescription{"lights_enabled", "boolean", ""}, value.navigation_lights_on);
    visit(types::FieldDescription{"landing_gear", "GearPosition", ""}, value.gear_position);
    visit(types::FieldDescription{"fuel_kg", "real", "kg"}, value.fuel_mass_kg);
  }
};

} // namespace sim::presentation
#endif
