#include <QCoreApplication>
#include <iostream>
#include <sim/application/MotionApplication.hpp>
#include <sim/application/MotionWorkspace.hpp>
#include <sim/catalog/ScenarioCatalog.hpp>

namespace
{
struct Sink final : sim::presentation::IMotionWorkspaceSink
{
  void on_motion_workspace_view(sim::presentation::MotionWorkspaceView /*view*/) noexcept override {}
};
} // namespace

int main(int argc, char** argv)
{
  try
  {
    QCoreApplication application(argc, argv);
    const auto args = QCoreApplication::arguments();
    if (args.size() != 2)
    {
      throw std::invalid_argument("Pfad zur erweiterten Katalog-Fixture fehlt.");
    }
    // Diese Datei wird gegen ein ausschließlich im Schema ergänztes Modell
    // gebaut. Parser, Workspace, Store und Projektionsmotor bleiben identisch.
    const auto plans = sim::catalog::read_scenario_catalog(std::filesystem::u8path(args.at(1).toStdString()));
    auto workspace = std::make_shared<sim::application::MotionWorkspace>("run", std::make_shared<Sink>());
    sim::application::MotionApplication observed("run", workspace);
    observed.register_entity({"e"}, "Aircraft");
    if (plans.size() != 1 || workspace->on_plan(plans.front().plan) != sim::entities::PlanResult::Accepted)
    {
      throw std::runtime_error("Erweiterten Katalogplan lesen und zuordnen.");
    }
    const sim::types::SourceObjectKey key{{"live"}, 1, "object", 1};
    observed.begin_source(key.source, 1);
    observed.bind_object(key, {"e"}, 10);
    sim::entities::MotionObservation sample{key, 1, {"run", 0}, {}};
    sample.motion.vertical_speed_mps = 3;
    if (observed.on_motion(sample) != sim::entities::ObservationResult::Accepted)
    {
      throw std::runtime_error("Erweiterte Beobachtung verarbeiten.");
    }
    const auto view = workspace->snapshot().front();
    if (!view.plan || view.plan->motion.vertical_speed_mps != 7 || view.observed.climb_rate_mps.value != 3 ||
        view.observed.run != "run")
    {
      throw std::runtime_error("Neue Größe separat in Planung und umbenannter Beobachtungsansicht darstellen.");
    }
    auto invalid = plans.front().plan;
    invalid.origin.revision = 2;
    invalid.motion.vertical_speed_mps = 101;
    if (workspace->on_plan(invalid) != sim::entities::PlanResult::InvalidPlan)
    {
      throw std::runtime_error("Die zusätzliche Schemagrenze muss auch für Pläne gelten.");
    }
    std::cout << "PASS: schema-only field addition reaches catalog, workspace and independent observed view\n";
    return 0;
  }
  catch (const std::exception& error)
  {
    std::cerr << error.what() << '\n';
    return 1;
  }
}
