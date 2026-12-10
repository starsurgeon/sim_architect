#include "MotionReader.hpp"
#include "ScenarioProducer.hpp"

#include <atomic>
#include <sen/kernel/kernel_config.h>
#include <sen/kernel/test_kernel.h>
#include <sim/sen_demo/Fixture.hpp>
#include <stdexcept>
#include <utility>

namespace sim::sen_demo
{
namespace
{
void add_component(sen::kernel::KernelConfig& config,
                   sen::kernel::Component& component,
                   const std::string& name,
                   unsigned group)
{
  sen::kernel::KernelConfig::ComponentToLoad item;
  item.component.instance = &component;
  item.component.info.name = name;
  item.config.group = group;
  config.addToLoad(std::move(item));
}
} // namespace

void run_motion_fixture(const std::shared_ptr<entities::IMotionFeedSink>& sink)
{
  if (!sink)
  {
    throw std::invalid_argument("SEN-Fixture braucht einen eigenen Übergabeport.");
  }
  const detail::ReaderConfig reader_config{"local.sim_demo", {"sen-demo-source"}, 1, "sen-demo"};
  std::atomic_bool rejected{false};
  auto reader = detail::make_motion_reader(reader_config, sink, rejected);
  auto producer = test::make_scenario_producer(reader_config.bus);
  sen::kernel::KernelConfig config;
  // SEN fährt die Gruppen beim Shutdown absteigend herunter. Der Reader in
  // Gruppe 3 löst deshalb seine Subscriptions vor der Testquelle in Gruppe 2.
  // Gruppen sind eine SEN-Lebenszyklusregel, keine zusätzlich erzeugten Qt-Threads.
  add_component(config, *producer, "scenario-producer", 2);
  add_component(config, *reader, "motion-reader", 3);
  {
    sen::kernel::TestKernel kernel(std::move(config));
    kernel.step(12); // Endliche virtuelle Testzeit; kein Anwendungs-poll().
  } // Alle SEN-Ausführungskontexte enden vor Komponenten und Übergabeport.
  if (rejected.load() || !sink->publish(entities::MotionSourceLost{reader_config.source, reader_config.epoch}))
  {
    throw std::runtime_error("Empfänger hat SEN-Testdaten abgewiesen.");
  }
}
} // namespace sim::sen_demo
