// Erzeugt aus dem eigenen Schema; keine Feldmechanik von Hand ergänzen.
#include "ProjectionEngine.hpp"

#include <sim/application/VehicleSystemsApplication.hpp>
#include <sim/entities/VehicleSystemsRules.hpp>

namespace sim::application
{
namespace
{
struct VehicleSystemsSchema
{
  using Observation = entities::VehicleSystemsObservation;
  using View = presentation::VehicleSystemsView;
  using Rules = entities::VehicleSystemsRules;
  using Sink = presentation::IVehicleSystemsViewSink;

  static View project(View next, const std::vector<detail::ProjectionContribution<Observation>>& inputs)
  {
    next.lights_enabled =
      detail::select_field(inputs, &Observation::systems, &entities::VehicleSystemsState::navigation_lights_on);
    next.landing_gear =
      detail::select_field(inputs, &Observation::systems, &entities::VehicleSystemsState::gear_position);
    next.fuel_kg = detail::select_field(inputs, &Observation::systems, &entities::VehicleSystemsState::fuel_mass_kg);
    return next;
  }

  static bool same_content(const View& a, const View& b)
  {
    if (!(a.lights_enabled == b.lights_enabled))
    {
      return false;
    }
    if (!(a.landing_gear == b.landing_gear))
    {
      return false;
    }
    if (!(a.fuel_kg == b.fuel_kg))
    {
      return false;
    }
    return true;
  }

  static void notify(Sink& sink, View view) noexcept
  {
    sink.on_vehicle_systems_view(std::move(view));
  }
};
} // namespace

struct VehicleSystemsApplication::Impl : detail::ProjectionEngine<VehicleSystemsSchema>
{
  using ProjectionEngine::ProjectionEngine;
};

VehicleSystemsApplication::VehicleSystemsApplication(std::string run,
                                                     std::shared_ptr<presentation::IVehicleSystemsViewSink> sink)
  : impl_(std::make_unique<Impl>(std::move(run), std::move(sink)))
{}

VehicleSystemsApplication::~VehicleSystemsApplication() = default;

void VehicleSystemsApplication::register_entity(const types::EntityId& entity, const std::string& label)
{
  impl_->register_entity(entity, label);
}

void VehicleSystemsApplication::begin_source(const types::SourceId& source, types::SourceEpoch epoch)
{
  impl_->begin_source(source, epoch);
}

void VehicleSystemsApplication::bind_object(const types::SourceObjectKey& key,
                                            const types::EntityId& entity,
                                            int priority)
{
  impl_->bind_object(key, entity, priority);
}

void VehicleSystemsApplication::disconnect_source(const types::SourceId& source, types::SourceEpoch epoch)
{
  impl_->disconnect_source(source, epoch);
}

void VehicleSystemsApplication::remove_object(const types::SourceObjectKey& key)
{
  impl_->remove_object(key);
}

entities::ObservationResult
VehicleSystemsApplication::on_vehicle_systems(entities::VehicleSystemsObservation observation)
{
  return impl_->on_observation(std::move(observation));
}

std::vector<presentation::VehicleSystemsView> VehicleSystemsApplication::snapshot() const
{
  return impl_->snapshot();
}

ProjectionStatistics VehicleSystemsApplication::statistics() const
{
  return impl_->statistics();
}
} // namespace sim::application
