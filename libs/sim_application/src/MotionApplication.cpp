// Erzeugt aus dem eigenen Schema; keine Feldmechanik von Hand ergänzen.
#include "ProjectionEngine.hpp"

#include <sim/application/MotionApplication.hpp>
#include <sim/entities/MotionRules.hpp>

namespace sim::application
{
namespace
{
struct MotionSchema
{
  using Observation = entities::MotionObservation;
  using View = presentation::EntityMotionView;
  using Rules = entities::MotionRules;
  using Sink = presentation::IMotionViewSink;

  static View project(View next, const std::vector<detail::ProjectionContribution<Observation>>& inputs)
  {
    next.position_wgs84 = detail::select_field(inputs, &Observation::motion, &entities::MotionState::position_wgs84);
    next.altitude_msl_m = detail::select_field(inputs, &Observation::motion, &entities::MotionState::altitude_msl_m);
    next.course_over_ground_deg =
      detail::select_field(inputs, &Observation::motion, &entities::MotionState::course_over_ground_deg);
    next.ground_speed_mps =
      detail::select_field(inputs, &Observation::motion, &entities::MotionState::ground_speed_mps);
    return next;
  }

  static bool same_content(const View& a, const View& b)
  {
    if (!(a.position_wgs84 == b.position_wgs84))
    {
      return false;
    }
    if (!(a.altitude_msl_m == b.altitude_msl_m))
    {
      return false;
    }
    if (!(a.course_over_ground_deg == b.course_over_ground_deg))
    {
      return false;
    }
    if (!(a.ground_speed_mps == b.ground_speed_mps))
    {
      return false;
    }
    return true;
  }

  static void notify(Sink& sink, View view) noexcept
  {
    sink.on_motion_view(std::move(view));
  }
};
} // namespace

struct MotionApplication::Impl : detail::ProjectionEngine<MotionSchema>
{
  using ProjectionEngine::ProjectionEngine;
};

MotionApplication::MotionApplication(std::string run, std::shared_ptr<presentation::IMotionViewSink> sink)
  : impl_(std::make_unique<Impl>(std::move(run), std::move(sink)))
{}

MotionApplication::~MotionApplication() = default;

void MotionApplication::register_entity(const types::EntityId& entity, const std::string& label)
{
  impl_->register_entity(entity, label);
}

void MotionApplication::begin_source(const types::SourceId& source, types::SourceEpoch epoch)
{
  impl_->begin_source(source, epoch);
}

void MotionApplication::bind_object(const types::SourceObjectKey& key, const types::EntityId& entity, int priority)
{
  impl_->bind_object(key, entity, priority);
}

void MotionApplication::disconnect_source(const types::SourceId& source, types::SourceEpoch epoch)
{
  impl_->disconnect_source(source, epoch);
}

void MotionApplication::remove_object(const types::SourceObjectKey& key)
{
  impl_->remove_object(key);
}

entities::ObservationResult MotionApplication::on_motion(entities::MotionObservation observation)
{
  return impl_->on_observation(std::move(observation));
}

std::vector<presentation::EntityMotionView> MotionApplication::snapshot() const
{
  return impl_->snapshot();
}

ProjectionStatistics MotionApplication::statistics() const
{
  return impl_->statistics();
}
} // namespace sim::application
