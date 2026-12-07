// Erzeugt aus dem eigenen Schema. Änderungen in schemas/ pflegen.
#ifndef SIM_GENERATED_VEHICLESYSTEMS_HPP
#define SIM_GENERATED_VEHICLESYSTEMS_HPP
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
enum class GearPosition : std::uint8_t
{
  Up,
  Down,
  Moving,
};

// Vollständiger Quellenlesestand, kein Delta; fehlend zieht den Feldbeitrag zurück.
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

struct VehicleSystemsObservation
{
  types::SourceObjectKey source_object;
  std::uint64_t sequence{};
  types::SimulationTime observed_at;
  VehicleSystemsState systems;
};

class IVehicleSystemsObservationSink
{
public:
  IVehicleSystemsObservationSink() = default;
  virtual ~IVehicleSystemsObservationSink() = default;
  IVehicleSystemsObservationSink(const IVehicleSystemsObservationSink&) = delete;
  IVehicleSystemsObservationSink& operator=(const IVehicleSystemsObservationSink&) = delete;
  IVehicleSystemsObservationSink(IVehicleSystemsObservationSink&&) = delete;
  IVehicleSystemsObservationSink& operator=(IVehicleSystemsObservationSink&&) = delete;
  // Synchroner Fachport im Anwendungsthread.
  [[nodiscard]] virtual ObservationResult on_vehicle_systems(VehicleSystemsObservation observation) = 0;
};

} // namespace sim::entities
#endif
