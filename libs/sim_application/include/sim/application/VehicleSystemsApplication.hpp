// Erzeugt aus dem eigenen Schema. Änderungen in schemas/ pflegen.
#ifndef SIM_GENERATED_VEHICLESYSTEMSAPPLICATION_HPP
#define SIM_GENERATED_VEHICLESYSTEMSAPPLICATION_HPP
#include <memory>
#include <sim/application/ProjectionStatistics.hpp>
#include <sim/entities/VehicleSystems.hpp>
#include <sim/presentation/VehicleSystemsView.hpp>

namespace sim::application
{
class VehicleSystemsApplication final : public entities::IVehicleSystemsObservationSink,
                                        public presentation::IVehicleSystemsViewReader
{
public:
  VehicleSystemsApplication(std::string run, std::shared_ptr<presentation::IVehicleSystemsViewSink> sink);
  ~VehicleSystemsApplication() override;
  VehicleSystemsApplication(const VehicleSystemsApplication&) = delete;
  VehicleSystemsApplication& operator=(const VehicleSystemsApplication&) = delete;
  VehicleSystemsApplication(VehicleSystemsApplication&&) = delete;
  VehicleSystemsApplication& operator=(VehicleSystemsApplication&&) = delete;
  void register_entity(const types::EntityId& entity, const std::string& label);
  void begin_source(const types::SourceId& source, types::SourceEpoch epoch);
  void bind_object(const types::SourceObjectKey& key, const types::EntityId& entity, int priority);
  void disconnect_source(const types::SourceId& source, types::SourceEpoch epoch);
  void remove_object(const types::SourceObjectKey& key);
  [[nodiscard]] entities::ObservationResult
  on_vehicle_systems(entities::VehicleSystemsObservation observation) override;
  [[nodiscard]] std::vector<presentation::VehicleSystemsView> snapshot() const override;
  [[nodiscard]] ProjectionStatistics statistics() const;

private:
  struct Impl;
  std::unique_ptr<Impl> impl_;
};
} // namespace sim::application
#endif
