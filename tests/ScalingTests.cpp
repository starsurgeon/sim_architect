#include <Scale1000Fixture.hpp>
#include <Scale100Fixture.hpp>
#include <Scale10Fixture.hpp>
#include <chrono>
#include <iostream>
#include <optional>
#include <stdexcept>

namespace
{
void expect(bool condition, const char* message)
{
  if (!condition)
  {
    throw std::runtime_error(message);
  }
}

template <class Fixture> struct Sink final : Fixture::Sink
{
  std::optional<typename Fixture::View> target;
  std::uint64_t notifications{};

  void on_view(typename Fixture::View view) noexcept override
  {
    ++notifications;
    if (view.entity.value == "500")
    {
      target = std::move(view);
    }
  }
};

template <class Fixture> void exercise()
{
  using Result = sim::entities::ObservationResult;
  auto sink = std::make_shared<Sink<Fixture>>();
  typename Fixture::App app("run", sink);
  app.begin_source({"low"}, 1);
  app.begin_source({"high"}, 1);
  // 2.000 Bindungen: der Updatepfad darf nur die beiden der Zielentität lesen.
  for (int n = 0; n < 1000; ++n)
  {
    const auto id = std::to_string(n);
    app.register_entity({id}, id);
    app.bind_object({{"low"}, 1, id, 1}, {id}, 1);
    app.bind_object({{"high"}, 1, id, 1}, {id}, 10);
  }
  typename Fixture::Observation low{{{"low"}, 1, "500", 1}, 1, {"run", 0}, {}};
  Fixture::fill(low, 10); // Tatsächlich ALLE Felder, auch Text, Enum und Position.
  expect(app.on_sample(low) == Result::Accepted, "Basisbeitrag annehmen.");
  auto high = low;
  high.source_object.source.value = "high";
  Fixture::fill(high, 20);
  expect(app.on_sample(high) == Result::Accepted, "Priorisierten Beitrag annehmen.");
  const auto& initial = sink->target.value();
  expect(initial.f0000.value == 20.0 && initial.f0001.value.value_or(false) && initial.f0002.value == 20 &&
           initial.f0003.value == "20",
         "Typisierte Feldauswahl.");
  expect(initial.f0000.origin == initial.f0003.origin, "Gemeinsame unveränderliche Herkunft.");
  const auto before = app.statistics();
  const auto notifications = sink->notifications;
  constexpr int updates = 100;
  const auto start = std::chrono::steady_clock::now();
  for (int n = 0; n < updates; ++n)
  {
    high.sequence = static_cast<std::uint64_t>(n) + 2;
    high.observed_at.elapsed_ms = n + 1;
    Fixture::fill(high, n + 21);
    expect(app.on_sample(high) == Result::Accepted, "Skalierungsupdate annehmen.");
  }
  const auto elapsed =
    std::chrono::duration_cast<std::chrono::microseconds>(std::chrono::steady_clock::now() - start).count();
  const auto after = app.statistics();
  expect(after.entities_projected - before.entities_projected == updates, "Genau eine Projektion je Update.");
  expect(after.contributions_read - before.contributions_read == updates * 2, "Nur zwei betroffene Bindungen.");
  expect(sink->notifications - notifications == updates, "Keine Benachrichtigung anderer Entitäten.");
  app.disconnect_source({"high"}, 1);
  const auto& fallback = sink->target.value();
  expect(fallback.f0000.value == 10.0 && fallback.f0003.value == "10" && fallback.f0000.origin &&
           fallback.f0000.origin->source.value == "low",
         "Quellenfallback bleibt korrekt.");
  std::cout << "scaling fields=" << Fixture::FIELD_COUNT << " entities=1000 bindings=2000 updates=" << updates
            << " elapsed_us=" << elapsed << " projected=" << after.entities_projected - before.entities_projected
            << " bindings_read=" << after.contributions_read - before.contributions_read << '\n';
}
} // namespace

int main()
{
  try
  {
    exercise<Scale10Fixture>();
    exercise<Scale100Fixture>();
    exercise<Scale1000Fixture>();
    return 0;
  }
  catch (const std::exception& error)
  {
    std::cerr << error.what() << '\n';
    return 1;
  }
}
