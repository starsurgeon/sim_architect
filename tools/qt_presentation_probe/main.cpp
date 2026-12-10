#include <QCoreApplication>
#include <QEventLoop>
#include <QTimer>
#include <QVariantMap>
#include <iostream>
#include <sim/application/MotionApplication.hpp>
#include <sim/application/MotionWorkspace.hpp>
#include <sim/catalog/ScenarioCatalog.hpp>
#include <sim/motion_runtime/MotionSessionController.hpp>
#include <sim/qt_presentation/MotionWorkspaceModel.hpp>
#include <type_traits>

namespace
{
void accept(sim::application::MotionApplication& application,
            const sim::types::EntityId& entity,
            sim::entities::MotionFeedEvent event)
{
  std::visit(
    [&](auto&& value) {
      using T = std::decay_t<decltype(value)>;
      if constexpr (std::is_same_v<T, sim::entities::MotionSourceReady>)
      {
        application.begin_source(value.source, value.epoch);
      }
      else if constexpr (std::is_same_v<T, sim::entities::MotionObjectDiscovered>)
      {
        application.bind_object(value.key, entity, 100);
      }
      else if constexpr (std::is_same_v<T, sim::entities::MotionObservation>)
      {
        if (application.on_motion(std::forward<decltype(value)>(value)) != sim::entities::ObservationResult::Accepted)
        {
          throw std::runtime_error("Beobachtung abgewiesen.");
        }
      }
      else if constexpr (std::is_same_v<T, sim::entities::MotionObjectRemoved>)
      {
        application.remove_object(value.key);
      }
      else
      {
        application.disconnect_source(value.source, value.epoch);
      }
    },
    std::move(event));
}

void verify(const sim::qt_presentation::MotionWorkspaceModel& model)
{
  using Model = sim::qt_presentation::MotionWorkspaceModel;
  const auto observed = model.data(model.index(0), Model::Role::ObservedRole).toMap().value("altitude_msl_m").toMap();
  const auto planned = model.data(model.index(0), Model::Role::PlannedRole).toMap().value("altitude_msl_m").toMap();
  if (!model.is_finished() || model.delivery_failed() || model.rowCount() != 1 ||
      observed.value("value").toDouble() != 1570 || observed.value("state") != "stale" ||
      planned.value("value").toDouble() != 1200)
  {
    throw std::runtime_error("Qt-Anzeige hat letzten Istwert, Veraltung oder getrennte Planung verloren.");
  }
}
} // namespace

int main(int argc, char** argv)
{
  QCoreApplication app(argc, argv);
  try
  {
    const auto args = QCoreApplication::arguments();
    if (args.size() != 3)
    {
      throw std::invalid_argument("Aufruf: sim-qt-presentation-probe MOTION_PLUGIN KATALOG");
    }
    const auto entries = sim::catalog::read_scenario_catalog(std::filesystem::u8path(args.at(2).toStdString()));
    if (entries.size() != 1)
    {
      throw std::invalid_argument("Die Demo erwartet einen Katalogeintrag.");
    }
    const auto& entry = entries.front();
    sim::qt_presentation::MotionWorkspaceModel model(entry.plan.target.run);
    auto workspace = std::make_shared<sim::application::MotionWorkspace>(entry.plan.target.run, model.sink());
    sim::application::MotionApplication application(entry.plan.target.run, workspace);
    application.register_entity(entry.plan.target.entity, entry.label);
    if (workspace->on_plan(entry.plan) != sim::entities::PlanResult::Accepted)
    {
      throw std::runtime_error("Planung fehlt.");
    }
    sim::qt_runtime::PluginCatalog catalog;
    sim::motion_runtime::MotionSessionController backend(catalog);
    QEventLoop loop;
    std::string error;
    bool model_finished = false;
    QObject::connect(&backend,
                     &sim::motion_runtime::MotionSessionController::motion_events_ready,
                     &loop,
                     [&](sim::entities::MotionFeedBatch batch) {
                       try
                       {
                         for (auto& event : batch)
                         {
                           accept(application, entry.plan.target.entity, std::move(event));
                         }
                       }
                       catch (const std::exception& failure)
                       {
                         error = failure.what();
                         backend.stop();
                       }
                     });
    // Backend-finished bestätigt den Bewegungsport, noch nicht die Qt-Anzeige.
    // Erst jetzt sind alle synchronen Kern-Callbacks beendet: Modell abschließen.
    QObject::connect(&backend,
                     &sim::motion_runtime::MotionSessionController::finished,
                     &loop,
                     [&](const sim::source::SourceStatus& terminal) {
                       if (terminal.state != sim::source::SourceState::Stopped)
                       {
                         error = terminal.detail;
                       }
                       model.finish();
                     });
    QObject::connect(&model, &sim::qt_presentation::MotionWorkspaceModel::finished, &loop, [&] {
      model_finished = true;
      loop.quit();
    });
    QTimer::singleShot(5000, &loop, &QEventLoop::quit);
    backend.start(args.at(1), {{"qt-presentation"}, {{"run", entry.plan.target.run}}});
    loop.exec();
    if (!error.empty() || !model_finished)
    {
      throw std::runtime_error(error.empty() ? "Qt-Probe-Timeout." : error);
    }
    verify(model);
    std::cout << "PASS: backend + catalog + domain core + Qt model; observed 1570 m stale; planned 1200 m\n";
    return 0;
  }
  catch (const std::exception& error)
  {
    std::cerr << error.what() << '\n';
    return 1;
  }
}
