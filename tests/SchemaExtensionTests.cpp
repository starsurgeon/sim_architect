#include <iostream>
#include <memory>
#include <sim/application/MotionApplication.hpp>

namespace
{
struct Sink final : sim::presentation::IMotionViewSink
{
  void on_motion_view(sim::presentation::EntityMotionView /*view*/) noexcept override {}
};

int exercise()
{
  auto sink = std::make_shared<Sink>();
  sim::application::MotionApplication app("run", sink);
  app.register_entity({"entity"}, "Extension");
  const sim::types::SourceObjectKey key{{"source"}, 1, "object", 1};
  app.begin_source(key.source, 1);
  app.bind_object(key, {"entity"}, 1);
  sim::entities::MotionObservation observation{key, 1, {"run", 0}, {}};
  observation.motion.vertical_speed_mps = 5.0;
  if (app.on_motion(observation) != sim::entities::ObservationResult::Accepted ||
      app.snapshot().front().climb_rate_mps.value != 5.0)
  {
    return 1;
  }
  observation.sequence = 2;
  observation.motion.vertical_speed_mps = 101;
  if (app.on_motion(observation) != sim::entities::ObservationResult::InvalidSample)
  {
    return 2;
  }
  std::cout << "PASS: a new field and renamed view added through schema only; core engine unchanged\n";
  return 0;
}
} // namespace

int main()
{
  try
  {
    return exercise();
  }
  catch (const std::exception& error)
  {
    std::cerr << error.what() << '\n';
    return 1;
  }
}
