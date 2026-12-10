#include <QCoreApplication>
#include <QEventLoop>
#include <QThread>
#include <QTimer>
#include <QVariantMap>
#include <iostream>
#include <limits>
#include <sim/qt_presentation/MotionWorkspaceModel.hpp>
#include <stdexcept>
#include <thread>

namespace
{
using Model = sim::qt_presentation::MotionWorkspaceModel;
using View = sim::presentation::MotionWorkspaceView;

void require(bool condition, const char* message)
{
  if (!condition)
  {
    throw std::runtime_error(message);
  }
}

View make_view(std::uint64_t revision, const std::string& entity = "aircraft", double altitude = 1500)
{
  View result;
  result.run = "run";
  result.observed.run = result.run;
  result.observed.entity = {entity};
  result.observed.label = "Aircraft";
  result.revision = revision;
  result.observed.altitude_msl_m = {
    altitude,
    sim::presentation::ValueState::Available,
    std::make_shared<sim::presentation::ValueOrigin>(sim::presentation::ValueOrigin{{"source"}, {"run", 50}}),
  };
  result.plan = sim::entities::MotionPlan{{"run", {entity}}, {"catalog", "entry", 1}, {}};
  result.plan->motion.altitude_msl_m = 1200;
  return result;
}

QVariantMap field(const Model& model, Model::Role role, const QString& name, int row = 0)
{
  return model.data(model.index(row, 0), role).toMap().value(name).toMap();
}

void finish(Model& model)
{
  QEventLoop loop;
  unsigned finished = 0;
  bool late = false;
  QObject::connect(&model, &Model::finished, &loop, [&] {
    ++finished;
    QTimer::singleShot(20, &loop, &QEventLoop::quit);
  });
  QObject::connect(&model, &Model::dataChanged, &loop, [&] {
    late = late || finished != 0;
  });
  QObject::connect(&model, &Model::rowsInserted, &loop, [&] {
    late = late || finished != 0;
  });
  QTimer::singleShot(2000, &loop, &QEventLoop::quit);
  model.finish();
  model.finish();
  require(!model.is_finished(), "Modellabschluss muss asynchron sein.");
  loop.exec();
  require(finished == 1 && model.is_finished() && !late, "Inkonsistenter Qt-Modellabschluss.");
}

void cross_thread_and_roles()
{
  Model model("run");
  int before = -1;
  int after = -1;
  int changed = 0;
  bool owner = true;
  QObject::connect(&model, &Model::rowsAboutToBeInserted, &model, [&] {
    before = model.rowCount();
  });
  QObject::connect(&model, &Model::rowsInserted, &model, [&] {
    after = model.rowCount();
  });
  QObject::connect(&model, &Model::dataChanged, &model, [&] {
    ++changed;
    owner = owner && QThread::currentThread() == model.thread();
  });
  const auto sink = model.sink();
  std::thread producer([sink] {
    for (std::uint64_t revision = 1; revision <= 70; ++revision)
    {
      auto view = make_view(revision, "aircraft", 1500 + static_cast<double>(revision));
      if (revision == 70)
      {
        view.observed.altitude_msl_m.state = sim::presentation::ValueState::Stale;
      }
      sink->on_motion_workspace_view(view);
      view.observed.altitude_msl_m.value = -1; // Die übergebene Kopie darf sich nicht nachträglich ändern.
    }
  });
  producer.join();
  require(model.rowCount() == 0, "Fremder Thread hat das Qt-Modell synchron geändert.");
  finish(model); // 70 Werte: alle Restansichten vor dem eigenen Modell-finished.
  require(before == 0 && after == 1 && changed == 69 && owner, "Qt-Signale/Einfügeprotokoll falsch.");
  require(!model.delivery_failed() && model.rowCount() == 1, "Ansichten gingen verloren.");
  require(model.roleNames().value(static_cast<int>(Model::Role::ObservedRole)) == "observed", "QML-Rolle fehlt.");
  require(model.data(model.index(0), Model::Role::EntityIdRole).toString() == "aircraft", "EntityId fehlt.");
  require(field(model, Model::Role::ObservedRole, "altitude_msl_m").value("value").toDouble() == 1570,
          "Letzte Beobachtung fehlt.");
  require(field(model, Model::Role::ObservedRole, "altitude_msl_m").value("state") == "stale", "Quellenverlust fehlt.");
  require(field(model, Model::Role::PlannedRole, "altitude_msl_m").value("value").toDouble() == 1200,
          "Planung wurde überschrieben.");
  require(!field(model, Model::Role::ObservedRole, "ground_speed_mps").value("value").isValid(),
          "Fehlender Wert darf nicht als Null erscheinen.");
  require(model.rowCount(model.index(0)) == 0 && !model.data({}).isValid(), "Ungültiger Index/Parent.");
  require(!model.setData(model.index(0), 42, static_cast<int>(Model::Role::ObservedRole)), "Modell muss lesend sein.");
}

void identity_revision_and_precision()
{
  Model model("run");
  const auto sink = model.sink();
  sink->on_motion_workspace_view(make_view(3, "aircraft", 1700));
  sink->on_motion_workspace_view(make_view(2, "aircraft", 1600));
  auto wrong = make_view(10, "aircraft", 9999);
  wrong.run = "other-run";
  sink->on_motion_workspace_view(wrong);
  auto second = make_view(std::numeric_limits<std::uint64_t>::max(), "second", 0);
  second.plan.reset();
  sink->on_motion_workspace_view(second);
  finish(model);
  require(model.rowCount() == 2, "Eigene Identitäten wurden vermischt.");
  require(field(model, Model::Role::ObservedRole, "altitude_msl_m").value("value").toDouble() == 1700,
          "Alte/fremde Ansicht überschreibt aktuellen Stand.");
  require(model.data(model.index(1), Model::Role::RevisionRole).toString() == "18446744073709551615",
          "Revision verliert Ganzzahlpräzision.");
  require(!model.data(model.index(1), Model::Role::HasPlanRole).toBool(), "Planung wurde erfunden.");
  require(field(model, Model::Role::ObservedRole, "altitude_msl_m", 1).value("value").toDouble() == 0,
          "Gültige Null ging verloren.");
  Model foreign("run");
  require(!foreign.data(model.index(0)).isValid(), "Index eines fremden Modells akzeptiert.");
}

void overload_and_destruction()
{
  Model model("run", nullptr, 1);
  unsigned failures = 0;
  QObject::connect(&model, &Model::delivery_failed_changed, &model, [&] {
    ++failures;
  });
  model.sink()->on_motion_workspace_view(make_view(1));
  model.sink()->on_motion_workspace_view(make_view(2));
  finish(model); // Abschluss überholt absichtlich den Überlast-Callback.
  require(model.delivery_failed() && failures == 1, "Überlast als erfolgreiche Anzeige ausgegeben.");
  auto disposable = std::make_unique<Model>("run");
  const auto sink = disposable->sink();
  std::thread producer([sink] {
    for (std::uint64_t revision = 1; revision <= 1000; ++revision)
    {
      sink->on_motion_workspace_view(make_view(revision));
    }
  });
  disposable.reset(); // Kanal schließen, bevor der QObject-Kontext verschwindet.
  producer.join();
  sink->on_motion_workspace_view(make_view(1001)); // Sichere, geschlossene Senke überlebt das Modell.
  bool rejected = false;
  std::thread caller([&] {
    try
    {
      static_cast<void>(model.rowCount());
    }
    catch (const std::logic_error&)
    {
      rejected = true;
    }
  });
  caller.join();
  require(rejected, "Modellzugriff aus fremdem Thread nicht erkannt.");
}

void finish_from_model_signal()
{
  Model model("run");
  QEventLoop loop;
  bool done = false;
  QObject::connect(&model, &Model::rowsInserted, &model, [&] {
    model.finish();
  });
  QObject::connect(&model, &Model::finished, &loop, [&] {
    done = true;
    loop.quit();
  });
  model.sink()->on_motion_workspace_view(make_view(1));
  model.sink()->on_motion_workspace_view(make_view(2));
  QTimer::singleShot(2000, &loop, &QEventLoop::quit);
  loop.exec();
  require(done && model.data(model.index(0), Model::Role::RevisionRole).toString() == "2",
          "Abschluss aus Modellsignal hat die aktuelle Zustellung unterbrochen.");
}
} // namespace

int main(int argc, char** argv)
{
  QCoreApplication app(argc, argv);
  try
  {
    cross_thread_and_roles();
    identity_revision_and_precision();
    overload_and_destruction();
    finish_from_model_signal();
    std::cout << "PASS: Qt presentation model; own values, threads, roles, final drain and overload verified\n";
    return 0;
  }
  catch (const std::exception& error)
  {
    std::cerr << error.what() << '\n';
    return 1;
  }
}
