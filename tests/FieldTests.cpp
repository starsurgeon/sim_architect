#include <iostream>
#include <memory>
#include <sim/application/MotionApplication.hpp>
#include <sim/application/VehicleSystemsApplication.hpp>
#include <sim/entities/VehicleSystemsRules.hpp>
#include <stdexcept>
#include <type_traits>

namespace
{
void expect(bool condition, const char* message)
{
  if (!condition)
  {
    throw std::runtime_error(message);
  }
}

struct VehicleSink final : sim::presentation::IVehicleSystemsViewSink
{
  void on_vehicle_systems_view(sim::presentation::VehicleSystemsView /*view*/) noexcept override {}
};

struct MotionSink final : sim::presentation::IMotionViewSink
{
  void on_motion_view(sim::presentation::EntityMotionView /*view*/) noexcept override {}
};

template <class T, class = void> struct HasCallsign : std::false_type
{};

template <class T> struct HasCallsign<T, std::void_t<decltype(std::declval<T>().radio_callsign)>> : std::true_type
{};

void mixed_fields()
{
  using Result = sim::entities::ObservationResult;
  using Gear = sim::entities::GearPosition;
  static_assert(!HasCallsign<sim::presentation::VehicleSystemsView>::value,
                "Eine Ansicht übernimmt nicht automatisch alle Quellenfelder.");
  auto sink = std::make_shared<VehicleSink>();
  sim::application::VehicleSystemsApplication app("run", sink);
  const sim::types::SourceObjectKey key{{"vehicle"}, 1, "object", 1};
  app.register_entity({"e"}, "Vehicle");
  app.begin_source(key.source, 1);
  app.bind_object(key, {"e"}, 10);
  sim::entities::VehicleSystemsObservation observation{key, 1, {"run", 0}, {false, Gear::Down, 25.0, "Alpha", 2}};
  expect(app.on_vehicle_systems(observation) == Result::Accepted, "Gemischte Feldtypen annehmen.");
  auto view = app.snapshot().front();
  expect(view.lights_enabled.value == false && view.landing_gear.value == Gear::Down && view.fuel_kg.value == 25,
         "Umbenannte Ansichtsfelder, false ist ein vorhandener Wert.");
  expect(view.fuel_kg.origin == view.lights_enabled.origin, "Herkunft einmal pro gewählter Beobachtung speichern.");
  static_assert(std::is_const_v<std::remove_reference_t<decltype(*view.fuel_kg.origin)>>);
  observation.sequence = 2;
  // Absichtlich fehlerhafter Adapterwert: genau dessen Zurückweisung wird geprüft.
  // NOLINTNEXTLINE(clang-analyzer-optin.core.EnumCastOutOfRange)
  observation.systems.gear_position = static_cast<Gear>(99);
  expect(app.on_vehicle_systems(observation) == Result::InvalidSample, "Unbekannten Enumwert abweisen.");
  observation.systems.gear_position = Gear::Up;
  observation.systems.radio_callsign = std::string(33, 'a');
  expect(app.on_vehicle_systems(observation) == Result::InvalidSample, "Textgrenze unabhängig von der Darstellung.");
  observation.systems.radio_callsign = "Bravo";
  observation.systems.crew_count = -1;
  expect(app.on_vehicle_systems(observation) == Result::InvalidSample, "Ganzzahlgrenze prüfen.");
  observation.systems.crew_count = 0;
  expect(app.on_vehicle_systems(observation) == Result::Accepted, "Korrigierten Wert gleicher Sequenz annehmen.");
  expect(sim::entities::VehicleSystemsRules::FIELDS.size() == 5 &&
           sim::entities::VehicleSystemsRules::FIELDS.at(2).unit == "kg",
         "Feldmetadaten aus demselben Schema.");
}

void affected_entities()
{
  auto sink = std::make_shared<MotionSink>();
  sim::application::MotionApplication app("run", sink);
  app.begin_source({"source"}, 1);
  for (int n = 0; n < 100; ++n)
  {
    const auto id = std::to_string(n);
    app.register_entity({id}, id);
    app.bind_object({{"source"}, 1, id, 1}, {id}, 1);
  }
  const auto before = app.statistics();
  expect(app.on_motion({{{"source"}, 1, "50", 1}, 1, {"run", 0}, {{}, 1000, 90, 200}}) ==
           sim::entities::ObservationResult::Accepted,
         "Einzelupdate.");
  const auto after = app.statistics();
  expect(after.entities_projected - before.entities_projected == 1, "Nur betroffene Entität projizieren.");
  expect(after.contributions_read - before.contributions_read == 1, "Keine Suche durch fremde Quellenbindungen.");
  app.disconnect_source({"source"}, 1);
  expect(app.statistics().entities_projected - after.entities_projected == 1,
         "Quellenverlust projiziert nur Entitäten mit einem Beitrag.");
}
} // namespace

int main()
{
  try
  {
    mixed_fields();
    affected_entities();
    std::cout << "PASS: mixed fields, independent views, shared provenance and indexed projection\n";
    return 0;
  }
  catch (const std::exception& error)
  {
    std::cerr << error.what() << '\n';
    return 1;
  }
}
