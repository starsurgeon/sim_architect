#include "ProbeReceiver.hpp"

#include <QCoreApplication>
#include <QEventLoop>
#include <QTimer>
#include <iostream>
#include <sim/motion_runtime/MotionSessionController.hpp>

int main(int argc, char** argv)
{
  QCoreApplication app(argc, argv);
  try
  {
    const auto args = QCoreApplication::arguments();
    if (args.size() != 2)
    {
      throw std::invalid_argument("Pfad zum regulären SEN-Testsession-Plugin fehlt.");
    }
    sim::qt_runtime::PluginCatalog catalog;
    sim::motion_runtime::MotionSessionController controller(catalog);
    sim::sen_demo::probe::ProbeReceiver receiver(true);
    QEventLoop loop;
    std::string error;
    bool completed = false;
    QObject::connect(&controller,
                     &sim::motion_runtime::MotionSessionController::motion_events_ready,
                     &loop,
                     [&](sim::entities::MotionFeedBatch batch) {
                       try
                       {
                         for (auto& event : batch)
                         {
                           receiver.accept(std::move(event));
                         }
                       }
                       catch (const std::exception& failure)
                       {
                         error = failure.what();
                         controller.stop();
                       }
                     });
    QObject::connect(&controller,
                     &sim::motion_runtime::MotionSessionController::finished,
                     &loop,
                     [&](const sim::source::SourceStatus& terminal) {
                       completed = terminal.state == sim::source::SourceState::Stopped;
                       if (!completed && error.empty())
                       {
                         error = terminal.detail;
                       }
                       loop.quit();
                     });
    QTimer::singleShot(10000, &loop, &QEventLoop::quit);
    controller.start(args.at(1), {{"sen-session"}, {{"mode", "multibus"}}});
    loop.exec();
    if (!completed || !error.empty())
    {
      throw std::runtime_error(error.empty() ? "SEN-Session-Timeout." : error);
    }
    receiver.verify();
    std::cout
      << "PASS: SEN through regular backend session and typed motion port; multibus state and planning verified\n";
    return 0;
  }
  catch (const std::exception& error)
  {
    std::cerr << error.what() << '\n';
    return 1;
  }
}
