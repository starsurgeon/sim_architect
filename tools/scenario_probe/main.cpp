#include "ScriptedMotionSource.hpp"

#include <QCoreApplication>
#include <iostream>
#include <sim/application/MotionApplication.hpp>
#include <sim/application/MotionWorkspace.hpp>
#include <sim/catalog/ScenarioCatalog.hpp>

namespace
{
struct Console final : sim::presentation::IMotionWorkspaceSink
{
  void on_motion_workspace_view(sim::presentation::MotionWorkspaceView view) noexcept override
  {
    std::cout << view.observed.label << " | observed_msl_m=";
    if (view.observed.altitude_msl_m.value)
    {
      std::cout << *view.observed.altitude_msl_m.value;
      if (view.observed.altitude_msl_m.state == sim::presentation::ValueState::Stale)
      {
        std::cout << " [stale]";
      }
    }
    else
    {
      std::cout << "unknown";
    }
    std::cout << " | planned_msl_m=";
    if (view.plan && view.plan->motion.altitude_msl_m)
    {
      std::cout << *view.plan->motion.altitude_msl_m;
    }
    else
    {
      std::cout << "unknown";
    }
    std::cout << '\n';
  }
};
} // namespace

int main(int argc, char** argv)
{
  try
  {
    QCoreApplication application(argc, argv);
    const auto arguments = QCoreApplication::arguments();
    if (arguments.size() != 2)
    {
      throw std::invalid_argument("Aufruf: sim-scenario-probe <scenario-catalog.json>");
    }
    const auto entries = sim::catalog::read_scenario_catalog(std::filesystem::u8path(arguments.at(1).toStdString()));
    if (entries.size() != 1)
    {
      throw std::invalid_argument("Die Probe erwartet genau einen Planungseintrag.");
    }
    const auto& entry = entries.front();
    auto console = std::make_shared<Console>();
    auto workspace = std::make_shared<sim::application::MotionWorkspace>(entry.plan.target.run, console);
    sim::application::MotionApplication observations(entry.plan.target.run, workspace);
    observations.register_entity(entry.plan.target.entity, entry.label);
    if (workspace->on_plan(entry.plan) != sim::entities::PlanResult::Accepted)
    {
      throw std::runtime_error("Planung konnte nicht zugeordnet werden.");
    }
    // Ausdrückliche Zuordnung einer Testbindung. Kein Abgleich über Namen
    // und keine Behauptung, dass ein Katalogeintrag ein SE-Objekt erzeugt.
    const sim::types::SourceObjectKey key{{"live-test"}, 1, "object-17", 1};
    observations.begin_source(key.source, 1);
    observations.bind_object(key, entry.plan.target.entity, 100);
    sim::examples::ScriptedMotionSource live(key, entry.plan.target.run);
    if (live.send(observations, {{}, 1500, 90, 200}, 100) != sim::entities::ObservationResult::Accepted)
    {
      throw std::runtime_error("Live-Beobachtung abgewiesen.");
    }
    observations.disconnect_source(key.source, 1);
    const auto final = workspace->snapshot().front();
    if (final.observed.altitude_msl_m.value != 1500 ||
        final.observed.altitude_msl_m.state != sim::presentation::ValueState::Stale || !final.plan ||
        final.plan->motion.altitude_msl_m != entry.plan.motion.altitude_msl_m)
    {
      throw std::runtime_error("Beobachtung und Planung wurden vermischt.");
    }
    std::cout << "PASS: B-01/B-02 observed state remains stale; catalog stays planning\n";
    return 0;
  }
  catch (const std::exception& error)
  {
    std::cerr << error.what() << '\n';
    return 1;
  }
}
