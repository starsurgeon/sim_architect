#include "Scenario.hpp"

#include <QCoreApplication>
#include <QPointer>
#include <iostream>

namespace
{
using sim::motion_probe::Options;
using sim::motion_probe::require;
using sim::motion_probe::Result;

Result run(sim::qt_runtime::PluginCatalog& catalog, const QString& file, Options options = {})
{
  sim::motion_probe::Scenario scenario(catalog, std::move(options));
  auto result = scenario.run(file);
  sim::motion_probe::verify_common(result);
  std::cout << "Session: values=" << result.observations << ", source ends=" << result.lost
            << ", detail=" << result.terminal.detail << '\n';
  return result;
}

void verify_values(const Result& result)
{
  require(result.terminal.state == sim::source::SourceState::Stopped, "Normaler Abschluss fehlt.");
  require(result.observations == 70 && result.lost == 1, "Nicht alle Werte/Quellenenden vor finished erhalten.");
  require(result.view.observed.altitude_msl_m.value == 1570, "Letzter Bewegungswert fehlt.");
  require(result.view.observed.altitude_msl_m.state == sim::presentation::ValueState::Stale,
          "Beendete Session muss letzte Werte als veraltet erhalten.");
}

void verify_failures(sim::qt_runtime::PluginCatalog& catalog, const QString& file, const QString& plain)
{
  const auto failed = run(catalog, file, {{{"fail_start", "true"}}});
  require(failed.terminal.state == sim::source::SourceState::Failed && failed.observations == 1 && failed.lost == 1,
          "Startfehler muss bereits gelieferte Werte sauber beenden.");
  require(failed.view.observed.altitude_msl_m.state == sim::presentation::ValueState::Stale,
          "Startfehler lässt eine veraltete Beobachtung zurück.");
  Options overflow;
  overflow.capacity = 2;
  overflow.defer_delivery = true;
  const auto overloaded = run(catalog, file, overflow);
  require(overloaded.terminal.state == sim::source::SourceState::Failed, "Überlast darf nicht als Erfolg enden.");
  if (!plain.isEmpty())
  {
    const auto unsupported = run(catalog, plain);
    require(unsupported.terminal.state == sim::source::SourceState::Failed && unsupported.observations == 0,
            "Fehlende Session-Fähigkeit muss vor start abgewiesen werden.");
  }
}

void destroy_during_final_delivery(sim::qt_runtime::PluginCatalog& catalog, const QString& file)
{
  QEventLoop loop;
  using Controller = sim::motion_runtime::MotionSessionController;
  QPointer<Controller> controller = new Controller(catalog);
  bool destroyed = false;
  QObject::connect(controller, &Controller::motion_events_ready, &loop, [&](const auto& batch) {
    for (const auto& event : batch)
    {
      if (std::holds_alternative<sim::entities::MotionSourceLost>(event))
      {
        delete controller.data();
        destroyed = true;
        QTimer::singleShot(20, &loop, &QEventLoop::quit);
        break;
      }
    }
  });
  controller->start(file, {{"delete-final"}, {{"omit_lost", "true"}}});
  QTimer::singleShot(3000, &loop, &QEventLoop::quit);
  loop.exec();
  delete controller.data(); // Auch bei Testfehler kein laufender Worker übrig lassen.
  require(destroyed && controller.isNull(), "Zerstörung im letzten Daten-Callback fehlgeschlagen.");
}

void run_contracts(sim::qt_runtime::PluginCatalog& catalog, const QString& file, const QString& plain)
{
  verify_values(run(catalog, file));
  Options backlog;
  backlog.defer_delivery = true;
  verify_values(run(catalog, file, backlog)); // 70 Werte passen nicht in ein 64er-Zustellbudget.
  verify_values(run(catalog, file, {{{"omit_lost", "true"}}}));
  Options early;
  early.backend.emplace("hold", "true");
  early.stop_on_first_value = true;
  const auto stopped = run(catalog, file, early);
  require(stopped.terminal.state == sim::source::SourceState::Stopped && stopped.observations >= 1 && stopped.lost == 1,
          "Expliziter Stop muss Datenversorgung nach Join beenden.");
  verify_failures(catalog, file, plain);
  destroy_during_final_delivery(catalog, file);
}
} // namespace

int main(int argc, char** argv)
{
  QCoreApplication app(argc, argv);
  try
  {
    const auto args = QCoreApplication::arguments();
    require(args.size() == 2 || args.size() == 3, "Aufruf: sim-motion-session-probe MOTION_PLUGIN [PLAIN_PLUGIN]");
    sim::qt_runtime::PluginCatalog catalog;
    run_contracts(catalog, args.at(1), args.size() == 3 ? args.at(2) : QString{});
    std::cout << "PASS: typed motion session; 70 values before finished; observed 1570 m stale; plan 1200 m separate\n";
    return 0;
  }
  catch (const std::exception& error)
  {
    std::cerr << error.what() << '\n';
    return 1;
  }
}
