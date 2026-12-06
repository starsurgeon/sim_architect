#include <QCoreApplication>
#include <QTimer>
#include <iostream>
#include <sim/qt_runtime/BackendSessionController.hpp>

int main(int argc, char** argv)
{
  QCoreApplication app(argc, argv);
  const auto args = QCoreApplication::arguments();
  if (args.size() != 3 || args.at(1) != QStringLiteral("--plugin"))
  {
    std::cerr << "Aufruf: sim-backend-probe --plugin <Bibliothek>\n";
    return 2;
  }
  try
  {
    sim::qt_runtime::PluginCatalog catalog;
    const auto info = catalog.inspect(args.at(2));
    std::cout << "plugin " << info.plugin_id.toStdString() << '\n';
    sim::qt_runtime::BackendSessionController controller(catalog);
    unsigned heartbeats = 0;
    QObject::connect(&controller,
                     &sim::qt_runtime::BackendSessionController::events_ready,
                     &app,
                     [&](const sim::source::EventBatch& batch) {
                       for (const auto& event : batch)
                       {
                         if (const auto* status = std::get_if<sim::source::SourceStatus>(&event))
                         {
                           std::cout << "status " << status->sequence << " | " << status->detail << '\n';
                         }
                         else
                         {
                           const auto& diagnostic = std::get<sim::source::Diagnostic>(event);
                           std::cout << "diagnostic " << diagnostic.sequence << " | " << diagnostic.code << '\n';
                           if (++heartbeats == 3)
                           {
                             controller.stop();
                           }
                         }
                       }
                     });
    QObject::connect(&controller,
                     &sim::qt_runtime::BackendSessionController::finished,
                     &app,
                     [&](const sim::source::SourceStatus& terminal) {
                       const bool ok = terminal.state == sim::source::SourceState::Stopped;
                       std::cout << "final " << (ok ? "Stopped" : "Failed") << '\n';
                       QCoreApplication::exit(ok ? 0 : 1);
                     });
    QTimer::singleShot(5000, &app, [&] {
      std::cerr << "Timeout\n";
      QCoreApplication::exit(1);
    });
    controller.start(args.at(2), {{"probe-source"}, {}});
    // Die Eventloop schläft bis Arbeit vorliegt. Kein poll(), kein sleep-Loop.
    return QCoreApplication::exec();
  }
  catch (const std::exception& error)
  {
    std::cerr << error.what() << '\n';
    return 1;
  }
}
