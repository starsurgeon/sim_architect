#include "FixturePluginApi.hpp"
#include "ProbeReceiver.hpp"

#include <QCoreApplication>
#include <QPluginLoader>
#include <QTimer>
#include <exception>
#include <iostream>
#include <sim/qt_support/detail/TypedQueuedEventChannel.hpp>
#include <sim/sen_demo/Fixture.hpp>
#include <stdexcept>
#include <string>
#include <thread>
#include <utility>

namespace
{
using Channel =
  sim::qt_support::detail::TypedQueuedEventChannel<sim::entities::MotionFeedEvent, sim::entities::IMotionFeedSink>;

void report_success(bool multibus)
{
  if (multibus)
  {
    std::cout << "PASS: embedded SEN multibus isolation/source loss; second source continues; planning separate\n";
  }
  else
  {
    std::cout << "PASS: embedded SEN discovery/update/removal; separate SEN producer/reader; "
                 "own values delivered in Qt thread; planning separate\n";
  }
}

const sim::sen_demo::IMotionFixture& load_fixture(QPluginLoader& loader)
{
  loader.setLoadHints(QLibrary::PreventUnloadHint);
  const auto* fixture = qobject_cast<sim::sen_demo::IMotionFixture*>(loader.instance());
  if (fixture == nullptr)
  {
    throw std::runtime_error("SEN-Testplugin fehlt oder implementiert nicht den eigenen Testport: " +
                             loader.errorString().toStdString());
  }
  return *fixture;
}
} // namespace

int main(int argc, char** argv)
{
  try
  {
    QCoreApplication qt(argc, argv);
    QObject context;
    const auto args = QCoreApplication::arguments();
    const bool multibus = args.size() == 3 && args.at(2) == QStringLiteral("--multibus");
    if (args.size() != 2 && !multibus)
    {
      throw std::invalid_argument("Aufruf: sim-sen-motion-probe PLUGIN [--multibus]");
    }
    QPluginLoader loader(args.at(1));
    const auto& fixture = load_fixture(loader);
    sim::sen_demo::probe::ProbeReceiver receiver(multibus);
    bool delivery_failed = false;
    auto channel = std::make_shared<Channel>(context, 128, [&](auto batch, bool overflow) {
      try
      {
        if (overflow)
        {
          throw std::runtime_error("Fachkanal überlastet.");
        }
        for (auto& event : batch)
        {
          receiver.accept(std::move(event));
        }
        if (receiver.finished())
        {
          QCoreApplication::quit();
        }
      }
      catch (const std::exception& error)
      {
        delivery_failed = true;
        std::cerr << error.what() << '\n';
        QCoreApplication::exit(1); // Keine Exception durch einen Qt-Handler reichen.
      }
    });
    std::exception_ptr worker_error;
    std::thread worker([&] {
      try
      {
        fixture.run(channel);
      }
      catch (...)
      {
        worker_error = std::current_exception();
        QMetaObject::invokeMethod(
          &context,
          [] {
            QCoreApplication::exit(1);
          },
          Qt::QueuedConnection);
      }
    });
    QTimer::singleShot(10000, &context, [] {
      QCoreApplication::exit(1);
    });
    const auto result = QCoreApplication::exec();
    // Der endliche Testworker endet ohne Rückfrage an den Qt-Thread. Erst
    // joinen, dann den Kanal schließen, zuletzt den QObject-Kontext zerstören.
    worker.join();
    channel->close();
    if (worker_error)
    {
      std::rethrow_exception(worker_error);
    }
    if (result != 0 || delivery_failed)
    {
      throw std::runtime_error("SEN-Probe wurde nicht vollständig zugestellt.");
    }
    receiver.verify();
    report_success(multibus);
    return 0;
  }
  catch (const std::exception& error)
  {
    std::cerr << error.what() << '\n';
    return 1;
  }
}
