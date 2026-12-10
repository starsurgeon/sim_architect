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
// Ausschließlich die endliche Testsimulation; der lesende Adapter kennt sie nicht.
std::unique_ptr<sen::kernel::Component> make_scenario_producer(std::string bus);
} // namespace sim::sen_demo::test
#endif
