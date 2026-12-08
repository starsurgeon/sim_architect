#include <functional>
#include <iostream>
#include <sim/application/MotionApplication.hpp>
#include <sim/application/MotionWorkspace.hpp>
#include <stdexcept>
#include <thread>

namespace
{
void expect(bool condition, const char* message)
{
  if (!condition)
  {
    throw std::runtime_error(message);
  }
}

struct Sink final : sim::presentation::IMotionWorkspaceSink
{
  std::vector<sim::presentation::MotionWorkspaceView> changes;
  std::function<void()> handler;

  void on_motion_workspace_view(sim::presentation::MotionWorkspaceView view) noexcept override
  try
  {
    changes.push_back(std::move(view));
    if (handler)
    {
      handler();
    }
  }
  catch (...)
  {
    std::terminate();
  }
};

void exercise()
{
  using sim::entities::PlanResult;
  using State = sim::presentation::ValueState;
  auto sink = std::make_shared<Sink>();
  auto workspace = std::make_shared<sim::application::MotionWorkspace>("run", sink);
  sim::application::MotionApplication observed("run", workspace);
  observed.register_entity({"e"}, "Aircraft");
  observed.register_entity({"other"}, "Other");
  sim::entities::MotionPlan plan{{"run", {"e"}}, {"catalog", "entry", 1}, {{}, 1200, 80, 180}};
  expect(workspace->on_plan(plan) == PlanResult::Accepted, "Planung zuordnen.");
  const sim::types::SourceObjectKey key{{"live"}, 1, "object", 1};
  observed.begin_source(key.source, 1);
  observed.bind_object(key, {"e"}, 100);
  expect(observed.on_motion({key, 1, {"run", 100}, {{}, 1500, 90, 200}}) == sim::entities::ObservationResult::Accepted,
         "Live-Beobachtung annehmen.");
  const auto current = sink->changes.back();
  expect(current.observed.altitude_msl_m.value == 1500 && current.plan && current.plan->motion.altitude_msl_m == 1200,
         "B-01: beide Rollen separat.");
  observed.disconnect_source(key.source, 1);
  const auto stale = sink->changes.back();
  expect(stale.observed.altitude_msl_m.value == 1500 && stale.observed.altitude_msl_m.state == State::Stale &&
           stale.plan && stale.plan->motion.altitude_msl_m == 1200,
         "B-02: kein Katalogfallback.");
  expect(stale.revision > current.revision, "Quellenverlust erzeugt neue gemeinsame Ansicht.");
  expect(current.observed.altitude_msl_m.state == State::Available, "Ältere Ansicht bleibt ein eigener Wert.");
  observed.remove_object(key);
  expect(!sink->changes.back().observed.altitude_msl_m.value && sink->changes.back().plan.has_value(),
         "Bindungsentfernung entfernt keine Planung.");
  const auto count = sink->changes.size();
  plan.target.run = "wrong-run";
  expect(workspace->on_plan(plan) == PlanResult::WrongRun, "Planung aus anderem Lauf abweisen.");
  plan.target.run = "run";
  plan.target.entity.value = "unknown";
  expect(workspace->on_plan(plan) == PlanResult::UnknownEntity, "Keine Korrelation über Anzeigenamen.");
  plan.target.entity.value = "e";
  expect(workspace->on_plan(plan) == PlanResult::OutOfOrder, "Gleiche Katalogrevision nicht erneut übernehmen.");
  plan.origin.catalog = "different";
  expect(workspace->on_plan(plan) == PlanResult::ConflictingOrigin, "Keine stille Auswahl anderer Planung.");
  plan.origin.catalog = "catalog";
  plan.origin.revision = 2;
  plan.motion.ground_speed_mps = -1;
  expect(workspace->on_plan(plan) == PlanResult::InvalidPlan, "Ungültige Fachwerte abweisen.");
  expect(sink->changes.size() == count, "Ablehnungen erzeugen keine neue Ansicht.");
  plan.motion.ground_speed_mps = 0;
  plan.motion.altitude_msl_m = 1300;
  bool reentrancy_rejected = false;
  sink->handler = [&] {
    try
    {
      static_cast<void>(workspace->on_plan(plan));
    }
    catch (const std::logic_error&)
    {
      reentrancy_rejected = true;
    }
  };
  expect(workspace->on_plan(plan) == PlanResult::Accepted, "Korrigierten Plan übernehmen.");
  sink->handler = {};
  expect(reentrancy_rejected, "Änderungsrückruf muss abgewiesen werden.");
  expect(current.plan && current.plan->motion.altitude_msl_m == 1200, "Früherer Planungslesestand bleibt erhalten.");
  bool wrong_thread_rejected = false;
  std::thread other_thread([&] {
    try
    {
      static_cast<void>(workspace->on_plan(plan));
    }
    catch (const std::logic_error&)
    {
      wrong_thread_rejected = true;
    }
  });
  other_thread.join();
  expect(wrong_thread_rejected, "Fremder Aufruferthread darf keine Planung verändern.");
  expect(workspace->snapshot().back().observed.entity.value == "other" && !workspace->snapshot().back().plan,
         "Andere Identität bleibt unberührt.");
}
} // namespace

int main()
{
  try
  {
    exercise();
    std::cout << "PASS: B-01/B-02, plan identity/version rules and independent snapshots\n";
    return 0;
  }
  catch (const std::exception& error)
  {
    std::cerr << error.what() << '\n';
    return 1;
  }
}
