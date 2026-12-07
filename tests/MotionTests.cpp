#include <functional>
#include <iostream>
#include <limits>
#include <memory>
#include <sim/application/MotionApplication.hpp>
#include <stdexcept>
#include <thread>

namespace
{
using Result = sim::entities::ObservationResult;
using Status = sim::presentation::ValueState;
using View = sim::presentation::EntityMotionView;
using Key = sim::types::SourceObjectKey;

class Checks
{
public:
  void expect(bool condition, const char* message)
  {
    ++count_;
    if (!condition)
    {
      throw std::runtime_error(message);
    }
  }

  template <class F> void invalid(F&& action)
  {
    bool rejected = false;
    try
    {
      action();
    }
    catch (const std::invalid_argument&)
    {
      rejected = true;
    }
    expect(rejected, "Ungültige Konfiguration muss abgewiesen werden.");
  }

  [[nodiscard]] unsigned count() const
  {
    return count_;
  }

private:
  unsigned count_ = 0;
};

struct RecordingSink final : sim::presentation::IMotionViewSink
{
  std::vector<View> changes;
  std::function<void()> callback;

  void on_motion_view(View view) noexcept override
  {
    changes.push_back(std::move(view));
    if (callback)
    {
      callback();
    }
  }
};

struct Fixture
{
  std::shared_ptr<RecordingSink> sink = std::make_shared<RecordingSink>();
  sim::application::MotionApplication app{"run-1", sink};
  sim::types::EntityId entity{"entity-1"};
  Key primary{{"a-source"}, 1, "a-object", 1};
  Key secondary{{"b-source"}, 1, "b-object", 1};

  Fixture()
  {
    app.register_entity(entity, "Entity One");
    app.begin_source(primary.source, primary.epoch);
    app.begin_source(secondary.source, secondary.epoch);
    app.bind_object(primary, entity, 100);
    app.bind_object(secondary, entity, 10);
  }

  [[nodiscard]] View view() const
  {
    return app.snapshot().front();
  }
};

sim::entities::MotionObservation
sample(const Key& key, std::uint64_t sequence, sim::entities::MotionState motion, std::int64_t time = 1000)
{
  return {key, sequence, {"run-1", time}, std::move(motion)};
}

void aggregation(Checks& checks)
{
  Fixture f;
  checks.expect(f.view().revision == 1 && !f.view().altitude_msl_m.value, "Initiale fehlende Werte.");
  checks.expect(f.app.on_motion(sample(f.secondary, 1, {{}, 1200, 180, {}})) == Result::Accepted, "Zweiter Beitrag.");
  checks.expect(f.app.on_motion(sample(f.primary, 1, {{}, {}, 0, 200})) == Result::Accepted, "Erster Beitrag.");
  auto view = f.view();
  checks.expect(view.altitude_msl_m.value == 1200 && view.course_over_ground_deg.value == 0, "Feldweise Aggregation.");
  checks.expect(view.altitude_msl_m.origin && view.altitude_msl_m.origin->source.value == "b-source", "Höhenherkunft.");
  checks.expect(view.course_over_ground_deg.origin && view.course_over_ground_deg.origin->source.value == "a-source",
                "Kurshöherpriorität.");
  checks.expect(view.ground_speed_mps.value == 200 && f.app.snapshot().size() == 1, "Zwei Quellen, eine Ansicht.");
  view.ground_speed_mps.value = 999;
  checks.expect(f.view().ground_speed_mps.value == 200, "Lesestand besitzt eigene Werte.");
  checks.expect(f.app.on_motion(sample(f.primary, 2, {{}, 1500, 90, 210}, 2000)) == Result::Accepted,
                "Höhe übernimmt.");
  checks.expect(f.view().altitude_msl_m.value == 1500, "Höhere Priorität gewinnt.");
  checks.expect(f.app.on_motion(sample(f.primary, 3, {}, 3000)) == Result::Accepted, "Leerer Vollstand erlaubt.");
  checks.expect(f.view().altitude_msl_m.value == 1200 && f.view().course_over_ground_deg.value == 180,
                "Felder zurückgezogen.");
  checks.expect(!f.view().ground_speed_mps.value, "Fehlend ist nicht der alte Wert.");
}

void loss_and_removal(Checks& checks)
{
  Fixture f;
  static_cast<void>(f.app.on_motion(sample(f.primary, 1, {{}, 1500, 90, 200})));
  static_cast<void>(f.app.on_motion(sample(f.secondary, 1, {{}, 1200, {}, {}})));
  f.app.disconnect_source(f.primary.source, 1);
  checks.expect(f.view().altitude_msl_m.value == 1200 && f.view().altitude_msl_m.state == Status::Available,
                "Verfügbarer Ersatz vor veraltetem Hochprioritätswert.");
  checks.expect(f.view().course_over_ground_deg.value == 90 && f.view().course_over_ground_deg.state == Status::Stale,
                "Letzter Kurs bleibt als veraltet erhalten.");
  const auto changes = f.sink->changes.size();
  f.app.disconnect_source(f.primary.source, 1);
  checks.expect(f.sink->changes.size() == changes, "Idempotenter Quellenverlust.");
  checks.expect(f.app.on_motion(sample(f.primary, 2, {})) == Result::SourceUnavailable, "Getrennte Quelle abweisen.");
  f.app.remove_object(f.primary);
  checks.expect(!f.view().course_over_ground_deg.value && f.view().course_over_ground_deg.state == Status::Unavailable,
                "Entfernung zieht Beitrag zurück.");
  checks.expect(f.view().altitude_msl_m.value == 1200 && f.app.snapshot().size() == 1,
                "Andere Quelle und Entity bleiben.");
}

void generations_and_epochs(Checks& checks)
{
  Fixture f;
  static_cast<void>(f.app.on_motion(sample(f.primary, 1, {{}, 1000, 90, {}})));
  f.app.remove_object(f.primary);
  checks.invalid([&] {
    f.app.bind_object(f.primary, f.entity, 100);
  });
  auto replacement = f.primary;
  replacement.generation = 2;
  f.app.bind_object(replacement, f.entity, 100);
  checks.expect(f.app.on_motion(sample(f.primary, 99, {})) == Result::WrongGeneration, "Alter Callback abweisen.");
  checks.expect(f.app.on_motion(sample(replacement, 1, {{}, 2000, {}, {}})) == Result::Accepted, "Neue Generation.");
  checks.invalid([&] {
    f.app.remove_object(f.primary);
  });
  checks.expect(f.view().altitude_msl_m.value == 2000, "Alte Entfernung verändert neue Bindung nicht.");
  f.app.begin_source(f.primary.source, 2);
  checks.expect(!f.view().altitude_msl_m.value, "Neue Epoch zieht frühere Beiträge zurück.");
  checks.expect(f.app.on_motion(sample(replacement, 2, {})) == Result::WrongEpoch, "Alte Sitzung abweisen.");
  replacement.epoch = 2;
  replacement.generation = 1;
  checks.expect(f.app.on_motion(sample(replacement, 1, {})) == Result::UnknownObject,
                "Neue Sitzung braucht neue Zuordnung.");
  f.app.bind_object(replacement, f.entity, 100);
  checks.expect(f.app.on_motion(sample(replacement, 1, {{}, 3000, {}, {}}, 0)) == Result::Accepted,
                "Neue Epoch neue Sequenz.");
  f.app.begin_source(replacement.source, 2);
  checks.expect(f.view().altitude_msl_m.value == 3000, "Wiederholter aktiver Start ist idempotent.");
  checks.invalid([&] {
    f.app.disconnect_source(replacement.source, 1);
  });
  f.app.disconnect_source(replacement.source, 2);
  checks.invalid([&] {
    f.app.begin_source(replacement.source, 2);
  });
}

void ordering(Checks& checks)
{
  Fixture f;
  checks.expect(f.app.on_motion(sample(f.primary, 5, {{}, 1200, {}, {}})) == Result::Accepted,
                "Sequenzlücken erlaubt.");
  const auto changes = f.sink->changes.size();
  checks.expect(f.app.on_motion(sample(f.primary, 5, {})) == Result::OutOfOrder, "Duplikat.");
  checks.expect(f.app.on_motion(sample(f.primary, 4, {})) == Result::OutOfOrder, "Alte Sequenz.");
  checks.expect(f.app.on_motion(sample(f.primary, 6, {}, 999)) == Result::TimeRegression, "Zeitregression.");
  checks.expect(f.view().altitude_msl_m.value == 1200 && f.sink->changes.size() == changes, "Ablehnung ohne Mutation.");
  checks.expect(f.app.on_motion(sample(f.primary, 6, {{}, 1200, {}, {}})) == Result::Accepted,
                "Abgelehnte Sequenz kann korrigiert ankommen.");
  checks.expect(f.sink->changes.size() == changes, "Gleicher sichtbarer Stand ohne neue Benachrichtigung.");
  checks.expect(f.app.on_motion(sample(f.primary, 7, {{}, 1200, {}, {}}, 2000)) == Result::Accepted,
                "Neuer Zeitbezug.");
  checks.expect(f.sink->changes.size() == changes + 1, "Zeitbezug ist Teil der Ansicht.");
}

void validation(Checks& checks)
{
  Fixture f;
  const auto invalid = [&](sim::entities::MotionState motion) {
    checks.expect(f.app.on_motion(sample(f.primary, 1, std::move(motion))) == Result::InvalidSample,
                  "Ungültige Werte.");
    checks.expect(f.view().revision == 1, "Ungültiger Wert ändert Ansicht nicht.");
  };
  invalid({{}, std::numeric_limits<double>::quiet_NaN(), {}, {}});
  invalid({{}, {}, std::numeric_limits<double>::infinity(), {}});
  invalid({{}, {}, 360, {}});
  invalid({{}, {}, -1, {}});
  invalid({{}, {}, {}, -0.1});
  invalid({sim::entities::GeoPosition{91, 0}, {}, {}, {}});
  invalid({sim::entities::GeoPosition{0, 181}, {}, {}, {}});
  invalid({sim::entities::GeoPosition{0, std::numeric_limits<double>::quiet_NaN()}, {}, {}, {}});
  auto value = sample(f.primary, 1, {});
  value.observed_at.run = "other-run";
  checks.expect(f.app.on_motion(value) == Result::WrongRun, "Fremde Zeitdomäne.");
  value.observed_at = {"run-1", -1};
  checks.expect(f.app.on_motion(value) == Result::InvalidSample, "Negative Laufzeit.");
  value.observed_at = {"run-1", 0};
  value.sequence = 0;
  checks.expect(f.app.on_motion(value) == Result::InvalidSample, "Sequenz null.");
  checks.expect(f.app.on_motion(sample(f.primary, 1, {sim::entities::GeoPosition{-90, 180}, -50, 0, 0}, 0)) ==
                  Result::Accepted,
                "Grenzwerte, negative MSL-Höhe und Nullgeschwindigkeit.");
}

void deterministic_selection(Checks& checks)
{
  Fixture f;
  auto equal = f.secondary;
  f.app.remove_object(equal);
  equal.generation = 2;
  f.app.bind_object(equal, f.entity, 100);
  static_cast<void>(f.app.on_motion(sample(equal, 1, {{}, 3000, {}, {}}, 5000)));
  static_cast<void>(f.app.on_motion(sample(f.primary, 1, {{}, 1000, {}, {}}, 1000)));
  checks.expect(f.view().altitude_msl_m.value == 1000, "Stabiler Quellen-Tie-Break vor Zeitvergleich.");
  Fixture reversed;
  reversed.app.remove_object(reversed.secondary);
  reversed.app.bind_object(equal, reversed.entity, 100);
  static_cast<void>(reversed.app.on_motion(sample(reversed.primary, 1, {{}, 1000, {}, {}}, 1000)));
  static_cast<void>(reversed.app.on_motion(sample(equal, 1, {{}, 3000, {}, {}}, 5000)));
  checks.expect(reversed.view().altitude_msl_m.value == f.view().altitude_msl_m.value,
                "Empfangsreihenfolge unabhängig.");
}

void multiple_entities(Checks& checks)
{
  Fixture f;
  const sim::types::EntityId second{"entity-2"};
  f.app.register_entity(second, "Entity Two");
  auto another = f.primary;
  another.object_id = "z-object";
  f.app.bind_object(another, second, 100);
  const auto changes = f.sink->changes.size();
  checks.expect(f.app.on_motion(sample(another, 1, {{}, 4000, 270, {}})) == Result::Accepted, "Zweite Entität.");
  const auto snapshot = f.app.snapshot();
  checks.expect(snapshot.size() == 2 && snapshot[1].entity.value == "entity-2", "Stabile Reihenfolge eigener IDs.");
  checks.expect(!snapshot[0].altitude_msl_m.value && snapshot[1].altitude_msl_m.value == 4000,
                "Beiträge bleiben getrennt.");
  checks.expect(f.sink->changes.size() == changes + 1 && f.sink->changes.back().entity.value == "entity-2",
                "Nur geänderte Entität benachrichtigen.");
  f.app.remove_object(another);
  another.generation = 2;
  f.app.bind_object(another, f.entity, 100);
  checks.expect(f.app.on_motion(sample(another, 1, {{}, 3000, {}, {}}, 5000)) == Result::Accepted,
                "Neue Bindung ausdrücklich anderer Entität zuordnen.");
  static_cast<void>(f.app.on_motion(sample(f.primary, 1, {{}, 1000, {}, {}}, 1000)));
  checks.expect(f.view().altitude_msl_m.value == 1000, "Gleiche Quelle: stabiler Objekt-Tie-Break.");
  f.app.remove_object(f.primary);
  checks.expect(f.view().altitude_msl_m.value == 3000 &&
                  f.app.snapshot()[1].altitude_msl_m.state == Status::Unavailable,
                "Entfernungsfallback ohne Vermischen eigener Entitäten.");
}

void configuration_and_context(Checks& checks)
{
  Fixture f;
  checks.invalid([&] {
    f.app.register_entity({"new"}, "");
  });
  checks.invalid([&] {
    f.app.register_entity(f.entity, "different");
  });
  checks.invalid([&] {
    f.app.bind_object(f.primary, {"unknown"}, 1);
  });
  checks.invalid([&] {
    f.app.bind_object(f.primary, f.entity, 1);
  });
  checks.invalid([&] {
    f.app.begin_source({"bad"}, 0);
  });
  checks.expect(f.app.on_motion(sample({{"unknown"}, 1, "object", 1}, 1, {})) == Result::UnknownSource,
                "Unbekannte Quelle.");
  checks.expect(f.app.on_motion(sample({f.primary.source, 1, "unknown", 1}, 1, {})) == Result::UnknownObject,
                "Unbekanntes Objekt.");
  bool read_rejected = false, write_rejected = false;
  std::thread caller([&] {
    try
    {
      static_cast<void>(f.app.snapshot());
    }
    catch (const std::logic_error&)
    {
      read_rejected = true;
    }
    try
    {
      f.app.begin_source({"other"}, 1);
    }
    catch (const std::logic_error&)
    {
      write_rejected = true;
    }
  });
  caller.join();
  checks.expect(read_rejected && write_rejected, "Lesen und Schreiben brauchen den Anwendungsthread.");
  bool reentrant_rejected = false, query_allowed = false;
  f.sink->callback = [&] {
    query_allowed = !f.app.snapshot().empty();
    try
    {
      f.app.begin_source({"reentrant"}, 1);
    }
    catch (const std::logic_error&)
    {
      reentrant_rejected = true;
    }
  };
  static_cast<void>(f.app.on_motion(sample(f.primary, 1, {{}, 1000, {}, {}})));
  checks.expect(reentrant_rejected && query_allowed, "Callback darf lesen, aber nicht reentrant ändern.");
  f.sink->callback = {};
  checks.expect(f.app.on_motion(sample(f.primary, 2, {}, 2000)) == Result::Accepted,
                "Normale Mutation danach möglich.");
}
} // namespace

int main()
{
  try
  {
    Checks checks;
    aggregation(checks);
    loss_and_removal(checks);
    generations_and_epochs(checks);
    ordering(checks);
    validation(checks);
    deterministic_selection(checks);
    multiple_entities(checks);
    configuration_and_context(checks);
    std::cout << "PASS: " << checks.count() << " motion core contract checks\n";
    return 0;
  }
  catch (const std::exception& error)
  {
    std::cerr << "FAIL: " << error.what() << '\n';
    return 1;
  }
}
