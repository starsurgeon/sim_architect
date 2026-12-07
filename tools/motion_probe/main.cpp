#include "ScriptedMotionSource.hpp"

#include <iostream>
#include <memory>
#include <sim/application/MotionApplication.hpp>
#include <stdexcept>

namespace
{
class ConsoleView final : public sim::presentation::IMotionViewSink
{
public:
  void on_motion_view(sim::presentation::EntityMotionView view) noexcept override
  {
    std::cout << "entity " << view.entity.value << " | revision " << view.revision;
    print("course_deg", view.course_over_ground_deg);
    print("altitude_msl_m", view.altitude_msl_m);
    print("ground_speed_mps", view.ground_speed_mps);
    std::cout << '\n';
  }

private:
  static void print(const char* label, const sim::presentation::PresentedValue<double>& field)
  {
    std::cout << " | " << label << '=';
    if (!field.value || !field.origin)
    {
      std::cout << "unavailable";
      return;
    }
    std::cout << *field.value << " [" << field.origin->source.value;
    if (field.state == sim::presentation::ValueState::Stale)
    {
      std::cout << ", stale";
    }
    std::cout << ']';
  }
};

void require(bool condition)
{
  if (!condition)
  {
    throw std::runtime_error("Unerwartete Projektion in der Bewegungsprobe.");
  }
}
} // namespace

int main()
{
  try
  {
    const auto sink = std::make_shared<ConsoleView>();
    sim::application::MotionApplication application("training-1", sink);
    const sim::types::EntityId entity{"entity-01"};
    const sim::types::SourceObjectKey live{{"live-test"}, 1, "object-17", 1};
    const sim::types::SourceObjectKey reference{{"reference-test"}, 1, "record-42", 1};
    application.register_entity(entity, "Flight Alpha");
    application.begin_source(live.source, live.epoch);
    application.begin_source(reference.source, reference.epoch);
    // Zwei unabhängige Quellenobjekte werden ausdrücklich derselben eigenen
    // Entität zugeordnet. Namen und Listenpositionen bestimmen diese Identität nicht.
    application.bind_object(live, entity, 100);
    application.bind_object(reference, entity, 10);
    sim::examples::ScriptedMotionSource live_source(live, "training-1");
    sim::examples::ScriptedMotionSource reference_source(reference, "training-1");
    require(reference_source.send(application, {{}, 1200, {}, {}}, 1000) == sim::entities::ObservationResult::Accepted);
    require(live_source.send(application, {sim::entities::GeoPosition{48, 11}, {}, 90, 200}, 1000) ==
            sim::entities::ObservationResult::Accepted);
    auto view = application.snapshot().front();
    require(view.altitude_msl_m.value == 1200 && view.course_over_ground_deg.value == 90);
    require(view.altitude_msl_m.origin && view.altitude_msl_m.origin->source.value == "reference-test");
    require(view.course_over_ground_deg.origin && view.course_over_ground_deg.origin->source.value == "live-test");
    require(live_source.send(application, {sim::entities::GeoPosition{48.1, 11.1}, 1500, 95, 205}, 2000) ==
            sim::entities::ObservationResult::Accepted);
    application.disconnect_source(live.source, live.epoch);
    view = application.snapshot().front();
    require(view.altitude_msl_m.value == 1200);
    require(view.course_over_ground_deg.state == sim::presentation::ValueState::Stale);
    application.remove_object(live);
    view = application.snapshot().front();
    require(!view.course_over_ground_deg.value && view.altitude_msl_m.value == 1200);
    std::cout << "final motion projection verified\n";
    return 0;
  }
  catch (const std::exception& error)
  {
    std::cerr << error.what() << '\n';
    return 1;
  }
}
