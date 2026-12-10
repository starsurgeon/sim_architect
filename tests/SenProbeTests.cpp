#include "ProbeReceiver.hpp"

#include <iostream>
#include <string>
#include <utility>

namespace
{
using sim::sen_demo::probe::ProbeReceiver;
using sim::sen_demo::probe::require;

sim::types::SourceObjectKey key(const std::string& source, const std::string& object)
{
  return {{source}, 1, object, 1};
}

struct Sample
{
  double height;
  double course;
  double speed;
};

void observe(ProbeReceiver& receiver, const sim::types::SourceObjectKey& object, std::uint64_t sequence, Sample sample)
{
  sim::entities::MotionObservation value{object, sequence, {"sen-demo", static_cast<std::int64_t>(sequence * 20)}, {}};
  value.motion.altitude_msl_m = sample.height;
  value.motion.course_over_ground_deg = sample.course;
  value.motion.ground_speed_mps = sample.speed;
  receiver.accept(std::move(value));
}

template <class Function> void expect_failure(Function function, const std::string& message)
{
  try
  {
    function();
  }
  catch (const std::runtime_error& error)
  {
    require(std::string(error.what()).find(message) != std::string::npos, "Unerwartete Fehlerdiagnose.");
    return;
  }
  throw std::runtime_error("Die fehlerhafte Zustellung wurde nicht erkannt.");
}

void single_bus()
{
  ProbeReceiver receiver;
  const auto first = key("sen-demo-source", "first");
  const auto second = key("sen-demo-source", "second");
  receiver.accept(sim::entities::MotionSourceReady{first.source, 1});
  receiver.accept(sim::entities::MotionObjectDiscovered{first, "first"});
  observe(receiver, first, 1, {1500, 90, 200});
  observe(receiver, first, 2, {1600, 95, 210});
  receiver.accept(sim::entities::MotionObjectRemoved{first});
  receiver.accept(sim::entities::MotionObjectDiscovered{second, "second"});
  observe(receiver, second, 3, {1800, 95, 210});
  receiver.accept(sim::entities::MotionSourceLost{first.source, 1});
  receiver.verify();
}

void multibus_trace(ProbeReceiver& receiver, double final_secondary_height)
{
  const auto first = key("sen-demo-primary", "same-first-id");
  const auto second = key("sen-demo-secondary", "same-first-id");
  const auto next_first = key("sen-demo-primary", "same-second-id");
  const auto next_second = key("sen-demo-secondary", "same-second-id");
  // Absichtlich gleiche opake IDs, Epochs und Sequenzen bei verschiedenen
  // Quellen. Nur die vollständige Quellenbindung darf Beiträge zuordnen.
  receiver.accept(sim::entities::MotionSourceReady{first.source, 1});
  receiver.accept(sim::entities::MotionSourceReady{second.source, 1});
  receiver.accept(sim::entities::MotionObjectDiscovered{first, "first"});
  receiver.accept(sim::entities::MotionObjectDiscovered{second, "first"});
  observe(receiver, first, 1, {1500, 90, 200});
  observe(receiver, second, 1, {2500, 190, 100});
  observe(receiver, first, 2, {1600, 95, 210});
  observe(receiver, second, 2, {2600, 195, 110});
  receiver.accept(sim::entities::MotionObjectRemoved{first});
  receiver.accept(sim::entities::MotionObjectDiscovered{next_first, "second"});
  observe(receiver, next_first, 3, {1800, 95, 210});
  receiver.accept(sim::entities::MotionSourceLost{first.source, 1});
  require(!receiver.finished(), "Der erste Quellenverlust beendet den Mehrbustest zu früh.");
  expect_failure(
    [&] {
      observe(receiver, next_first, 4, {1900, 100, 220});
    },
    "Quellenlebensdauer");
  receiver.accept(sim::entities::MotionObjectRemoved{second});
  receiver.accept(sim::entities::MotionObjectDiscovered{next_second, "second"});
  observe(receiver, next_second, 3, {final_secondary_height, 195, 110});
  receiver.accept(sim::entities::MotionSourceLost{second.source, 1});
}
} // namespace

int main()
{
  try
  {
    single_bus();
    ProbeReceiver receiver(true);
    multibus_trace(receiver, 2800);
    receiver.verify();
    ProbeReceiver mixed_values(true);
    multibus_trace(mixed_values, 1800); // Falscher, aber fachlich gültiger Wert vom anderen Bus.
    expect_failure(
      [&] {
        mixed_values.verify();
      },
      "Letzte Höhe");
    std::cout << "PASS: single/multibus receiver contracts, colliding IDs, independent loss and crosstalk detection\n";
    return 0;
  }
  catch (const std::exception& error)
  {
    std::cerr << error.what() << '\n';
    return 1;
  }
}
