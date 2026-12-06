#include <QCoreApplication>
#include <QEventLoop>
#include <QThread>
#include <QTimer>
#include <iostream>
#include <sim/qt_runtime/BackendSessionController.hpp>
#include <thread>

namespace
{
int checks = 0;

void expect(bool value, const char* message)
{
  ++checks;
  if (!value)
    throw std::runtime_error(message);
}

template <class F> void expect_error(F&& action)
{
  bool failed = false;
  try
  {
    action();
  }
  catch (const sim::source::BackendError&)
  {
    failed = true;
  }
  expect(failed, "BackendError erwartet");
}

struct Result
{
  sim::source::SourceStatus terminal;
  unsigned diagnostics = 0, finished = 0;
  bool correct_thread = true, correct_source = true, monotonic = true, timed_out = false, late_event = false;
};

Result run(sim::qt_runtime::PluginCatalog& catalog,
           const QString& file,
           const std::map<std::string, std::string>& options = {},
           std::size_t capacity = 4096,
           unsigned receiver_delay_ms = 0)
{
  QEventLoop loop;
  sim::qt_runtime::BackendSessionController controller(catalog, nullptr, capacity);
  Result result;
  std::uint64_t last_sequence = 0;
  QTimer timeout;
  timeout.setSingleShot(true);
  QObject::connect(&timeout, &QTimer::timeout, &loop, [&] {
    result.timed_out = true;
    loop.quit();
  });
  QObject::connect(&controller,
                   &sim::qt_runtime::BackendSessionController::events_ready,
                   &loop,
                   [&](const sim::source::EventBatch& batch) {
                     result.correct_thread =
                       result.correct_thread && QThread::currentThread() == QCoreApplication::instance()->thread();
                     result.late_event = result.late_event || result.finished != 0;
                     for (const auto& event : batch)
                     {
                       std::visit(
                         [&](const auto& value) {
                           result.correct_source = result.correct_source && value.source.value == "test-source";
                           result.monotonic = result.monotonic && value.sequence > last_sequence;
                           last_sequence = value.sequence;
                         },
                         event);
                       if (std::holds_alternative<sim::source::Diagnostic>(event) && ++result.diagnostics == 3)
                         controller.stop();
                     }
                   });
  QObject::connect(&controller,
                   &sim::qt_runtime::BackendSessionController::finished,
                   &loop,
                   [&](const sim::source::SourceStatus& terminal) {
                     result.terminal = terminal;
                     ++result.finished;
                     QTimer::singleShot(30, &loop, &QEventLoop::quit);
                   });
  controller.start(file, {{"test-source"}, options});
  if (receiver_delay_ms != 0)
    QThread::msleep(receiver_delay_ms);
  timeout.start(3000);
  loop.exec();
  expect(!result.timed_out, "Session-Timeout");
  expect(result.finished == 1, "Genau ein Abschluss erwartet");
  expect(!result.late_event, "Keine Daten nach finished");
  expect(result.correct_thread, "Zustellung im Empfängerthread erwartet");
  expect(result.correct_source, "Nur eigene Quellen-ID erwartet");
  expect(result.monotonic, "Monotone gemeinsame Sequenz erwartet");
  return result;
}
} // namespace

int main(int argc, char** argv)
{
  QCoreApplication app(argc, argv);
  try
  {
    expect(argc == 5, "Vier Plugin-Dateien erwartet");
    const auto args = app.arguments();
    sim::qt_runtime::PluginCatalog catalog;
    const auto info = catalog.inspect(args.at(1));
    expect(info.plugin_id == QStringLiteral("sim.backend.test"), "Plugin-ID");
    expect(info.capabilities.contains(QStringLiteral("source.lifecycle")), "Metadaten-Capability");
    expect_error([&] {
      static_cast<void>(catalog.inspect(QStringLiteral("missing-plugin")));
    });
    expect_error([&] {
      static_cast<void>(catalog.inspect(args.at(2)));
    });
    expect_error([&] {
      static_cast<void>(catalog.inspect(args.at(3)));
    });
    {
      sim::qt_runtime::BackendSessionController controller(catalog);
      expect_error([&] {
        controller.start(args.at(4), {{"fixture"}, {}});
      });
      expect_error([&] {
        controller.start(args.at(1), {{""}, {}});
      });
      bool wrong_thread_rejected = false;
      std::thread caller([&] {
        try
        {
          controller.stop();
        }
        catch (const sim::source::BackendError&)
        {
          wrong_thread_rejected = true;
        }
      });
      caller.join();
      expect(wrong_thread_rejected, "Falscher Owner-Thread muss abgewiesen werden");
    }
    const auto normal = run(catalog, args.at(1));
    expect(normal.terminal.state == sim::source::SourceState::Stopped && normal.diagnostics >= 3,
           "Ereignisgesteuerter Normalbetrieb");
    expect(run(catalog, args.at(1), {{"fail_start", "true"}}).terminal.state == sim::source::SourceState::Failed,
           "Startfehler");
    expect(run(catalog, args.at(1), {{"unknown", "true"}}).terminal.state == sim::source::SourceState::Failed,
           "Factory-Fehler");
    expect(run(catalog, args.at(1), {{"invalid_source", "true"}}).terminal.state == sim::source::SourceState::Failed,
           "Quellenprüfung");
    expect(run(catalog, args.at(1), {{"burst", "true"}}, 8).terminal.state == sim::source::SourceState::Failed,
           "Überlast darf nicht still bleiben");
    expect(run(catalog, args.at(1), {}, 32, 800).terminal.state == sim::source::SourceState::Failed,
           "Langsamer Empfänger muss sichtbar überlasten");
    {
      QEventLoop loop;
      sim::qt_runtime::BackendSessionController first(catalog), second(catalog);
      unsigned ended = 0;
      auto done = [&](const sim::source::SourceStatus&) {
        if (++ended == 2)
          loop.quit();
      };
      QObject::connect(&first, &sim::qt_runtime::BackendSessionController::finished, &loop, done);
      QObject::connect(&second, &sim::qt_runtime::BackendSessionController::finished, &loop, done);
      first.start(args.at(1), {{"first"}, {}});
      second.start(args.at(1), {{"second"}, {}});
      QTimer::singleShot(30, &loop, [&] {
        first.stop();
        first.stop();
        second.stop();
      });
      QTimer::singleShot(3000, &loop, &QEventLoop::quit);
      loop.exec();
      expect(ended == 2, "Unabhängige Sessions / idempotenter Stop");
      expect_error([&] {
        first.start(args.at(1), {{"again"}, {}});
      });
    }
    {
      sim::qt_runtime::BackendSessionController controller(catalog);
      controller.start(args.at(1), {{"destroy-active"}, {}});
    }
    expect(true, "Aktive Session geordnet zerstört");
    std::cout << "PASS: " << checks << " Qt plugin / event contract checks\n";
    return 0;
  }
  catch (const std::exception& error)
  {
    std::cerr << "FAIL: " << error.what() << '\n';
    return 1;
  }
}
