// Erzeugt aus dem eigenen Schema. Änderungen in schemas/ pflegen.
#ifndef SIM_GENERATED_VEHICLESYSTEMS_HPP
#define SIM_GENERATED_VEHICLESYSTEMS_HPP
#include <cstdint>
#include <sim/entities/VehicleSystemsValues.hpp>
#include <sim/types/Observation.hpp>
#include <sim/types/ObservationResult.hpp>

namespace sim::entities
{
using types::ObservationResult;

// Vollständiger Quellenlesestand, kein Delta; fehlend zieht den Feldbeitrag zurück.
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
