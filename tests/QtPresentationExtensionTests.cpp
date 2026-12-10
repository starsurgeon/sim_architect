#include <QCoreApplication>
#include <QEventLoop>
#include <QTimer>
#include <QVariantMap>
#include <iostream>
#include <sim/application/MotionApplication.hpp>
#include <sim/application/MotionWorkspace.hpp>
#include <sim/catalog/ScenarioCatalog.hpp>
#include <sim/qt_presentation/MotionWorkspaceModel.hpp>
#include <stdexcept>

int main(int argc, char** argv)
{
  QCoreApplication app(argc, argv);
  try
  {
    if (argc != 2)
    {
      throw std::invalid_argument("Erweiterter Katalogpfad fehlt.");
    }
    const auto path = QCoreApplication::arguments().at(1).toStdString();
    const auto entry = sim::catalog::read_scenario_catalog(std::filesystem::u8path(path)).front();
    using Model = sim::qt_presentation::MotionWorkspaceModel;
    Model model(entry.plan.target.run);
    auto workspace = std::make_shared<sim::application::MotionWorkspace>(entry.plan.target.run, model.sink());
    sim::application::MotionApplication application(entry.plan.target.run, workspace);
    application.register_entity(entry.plan.target.entity, entry.label);
    if (workspace->on_plan(entry.plan) != sim::entities::PlanResult::Accepted)
    {
      return 1;
    }
    const sim::types::SourceObjectKey key{{"live"}, 1, "object", 1};
    application.begin_source(key.source, 1);
    application.bind_object(key, entry.plan.target.entity, 100);
    sim::entities::MotionObservation observation{key, 1, {entry.plan.target.run, 0}, {}};
    observation.motion.vertical_speed_mps = 3;
    if (application.on_motion(observation) != sim::entities::ObservationResult::Accepted)
    {
      return 1;
    }
    application.disconnect_source(key.source, 1);
    QEventLoop loop;
    QObject::connect(&model, &Model::finished, &loop, &QEventLoop::quit);
    QTimer::singleShot(2000, &loop, &QEventLoop::quit);
    model.finish();
    loop.exec();
    const auto observed = model.data(model.index(0), Model::Role::ObservedRole).toMap();
    const auto planned = model.data(model.index(0), Model::Role::PlannedRole).toMap();
    const auto climb = observed.value("climb_rate_mps").toMap();
    if (!model.is_finished() || model.delivery_failed() || observed.size() != 5 || planned.size() != 5 ||
        observed.contains("vertical_speed_mps") || climb.value("value").toDouble() != 3 ||
        climb.value("state") != "stale" || planned.value("climb_rate_mps").toMap().value("value").toDouble() != 7)
    {
      throw std::runtime_error("Schema-Erweiterung oder unabhängiger Ansichtsname fehlt in Qt-Rollen.");
    }
    std::cout << "PASS: schema-only field addition reaches Qt observed/planned roles under own view name\n";
    return 0;
  }
  catch (const std::exception& error)
  {
    std::cerr << error.what() << '\n';
    return 1;
  }
}
