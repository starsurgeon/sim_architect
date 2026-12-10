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
  detail::ReaderControl control;
  auto reader = detail::make_motion_reader(reader_config, sink, rejected, control);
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

void run_multibus_fixture(const std::shared_ptr<entities::IMotionFeedSink>& sink)
{
  if (!sink)
  {
    throw std::invalid_argument("SEN-Fixture braucht einen eigenen Übergabeport.");
  }
  const detail::ReaderConfig primary{"local.sim_primary", {"sen-demo-primary"}, 1, "sen-demo"};
  const detail::ReaderConfig secondary{"local.sim_secondary", {"sen-demo-secondary"}, 1, "sen-demo"};
  std::atomic_bool rejected{false};
  detail::ReaderControl primary_control;
  detail::ReaderControl secondary_control;
  auto first_reader = detail::make_motion_reader(primary, sink, rejected, primary_control);
  auto second_reader = detail::make_motion_reader(secondary, sink, rejected, secondary_control);
  auto first_producer = test::make_scenario_producer(primary.bus);
  auto second_producer = test::make_scenario_producer(secondary.bus, {1000, 100, -100, 6});
  sen::kernel::KernelConfig config;
  add_component(config, *first_producer, "primary-producer", 2);
  add_component(config, *second_producer, "secondary-producer", 2);
  add_component(config, *first_reader, "primary-reader", 3);
  add_component(config, *second_reader, "secondary-reader", 3);
  {
    sen::kernel::TestKernel kernel(std::move(config));
    kernel.step(8);
    // Der Testworker setzt nur ein atomares Signal. Das Abmelden und die
    // Quellenverlustmeldung erfolgen anschließend im SEN-Kontext des Readers.
    primary_control.stop_requested.store(true);
    kernel.step(12); // Die zweite Quelle erzeugt und ändert weiterhin Objekte.
    if (!primary_control.stopped.load())
    {
      throw std::runtime_error("Der erste SEN-Reader hat sein Stoppsignal nicht verarbeitet.");
    }
  }
  // Der erste Reader hat seinen Quellenverlust bereits genau einmal gemeldet.
  // Nur die zweite Quelle endet mit dem vollständigen Kernel-Shutdown.
  if (rejected.load() || !sink->publish(entities::MotionSourceLost{secondary.source, secondary.epoch}))
  {
    throw std::runtime_error("Empfänger hat SEN-Mehrbusdaten abgewiesen.");
  }
}
} // namespace sim::sen_demo
