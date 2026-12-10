#ifndef SIM_SEN_DEMO_SCENARIO_PRODUCER_HPP
#define SIM_SEN_DEMO_SCENARIO_PRODUCER_HPP
#include <memory>
#include <string>

namespace sen::kernel
{
class Component;
}

namespace sim::sen_demo::test
{
// Variation des gleichen Ablaufs: gleiche Objektnamen auf zwei Bussen, aber
// unterscheidbare Werte und ein späterer Start der zweiten Testquelle.
struct ScenarioVariation
{
  double altitude_offset_m{};
  double course_offset_deg{};
  double speed_offset_mps{};
  unsigned start_cycle{};
};

// Ausschließlich die endliche Testsimulation; der lesende Adapter kennt sie nicht.
std::unique_ptr<sen::kernel::Component> make_scenario_producer(std::string bus, ScenarioVariation variation = {});
} // namespace sim::sen_demo::test
#endif
