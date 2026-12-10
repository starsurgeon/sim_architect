#include "FixturePluginApi.hpp"
#include "TypedQueuedEventChannel.hpp"

#include <QCoreApplication>
#include <QPluginLoader>
#include <QTimer>
#include <exception>
#include <iostream>
#include <sim/application/MotionApplication.hpp>
#include <sim/application/MotionWorkspace.hpp>
#include <sim/sen_demo/Fixture.hpp>
#include <stdexcept>
#include <string>
#include <thread>
#include <type_traits>
#include <utility>

namespace
{
using Channel =
  sim::qt_runtime::detail::TypedQueuedEventChannel<sim::entities::MotionFeedEvent, sim::entities::IMotionFeedSink>;

struct ViewSink final : sim::presentation::IMotionWorkspaceSink
{
  void on_motion_workspace_view(sim::presentation::MotionWorkspaceView /*view*/) noexcept override {}
};

class Receiver final
{
public:
  Receiver()
    : workspace_(std::make_shared<sim::application::MotionWorkspace>("sen-demo", std::make_shared<ViewSink>()))
    , application_("sen-demo", workspace_)
  {
    application_.register_entity({"demo-entity"}, "Integration aircraft");
    sim::entities::MotionPlan plan{{"sen-demo", {"demo-entity"}}, {"demo-planning", "entry", 1}, {}};
    plan.motion.altitude_msl_m = 1200;
    if (workspace_->on_plan(plan) != sim::entities::PlanResult::Accepted)
    {
      throw std::runtime_error("Planung konnte nicht angelegt werden.");
    }
  }

  void accept(sim::entities::MotionFeedEvent event)
  {
    if (owner_ != std::this_thread::get_id())
    {
      throw std::logic_error("Fachdaten müssen im Anwendungsthread verarbeitet werden.");
    }
    std::visit(
      [this](auto&& value) {
        using T = std::decay_t<decltype(value)>;
        if constexpr (std::is_same_v<T, sim::entities::MotionSourceReady>)
        {
          application_.begin_source(value.source, value.epoch);
        }
        else if constexpr (std::is_same_v<T, sim::entities::MotionObjectDiscovered>)
        {
          // Nur diese Fixture ordnet zwei nacheinander gelieferte Testobjekte
          // ausdrücklich derselben eigenen Identität zu. Kein Namensmatching.
          application_.bind_object(value.key, {"demo-entity"}, 100);
          ++discovered_;
        }
        else if constexpr (std::is_same_v<T, sim::entities::MotionObservation>)
        {
          const auto height = value.motion.altitude_msl_m;
          if (application_.on_motion(std::forward<decltype(value)>(value)) !=
              sim::entities::ObservationResult::Accepted)
          {
            throw std::runtime_error("Beobachtung abgewiesen.");
          }
          initial_seen_ = initial_seen_ || height == 1500;
          changed_seen_ = changed_seen_ || height == 1600;
        }
        else if constexpr (std::is_same_v<T, sim::entities::MotionObjectRemoved>)
        {
          application_.remove_object(value.key);
          ++removed_;
        }
        else
        {
          application_.disconnect_source(value.source, value.epoch);
          finished_ = true;
        }
      },
      std::move(event));
  }

  [[nodiscard]] bool finished() const
  {
    return finished_;
  }

  void verify() const
  {
    // Einzelne Erwartungen liefern bei einem echten SEN-Lauf eine brauchbare
    // Diagnose. Insbesondere Objektentfernung und Quellenverlust sind zwei
    // fachlich unterschiedliche Ereignisse und dürfen nicht zusammenfallen.
    const auto require = [](bool condition, const std::string& message) {
      if (!condition)
      {
        throw std::runtime_error(message);
      }
    };
    require(finished_, "SEN-Quellenverlust wurde nicht zugestellt.");
    require(discovered_ == 2, "SEN-Discovery: erwartet 2, empfangen " + std::to_string(discovered_) + ".");
    require(removed_ == 1, "SEN-Objektentfernung: erwartet 1, empfangen " + std::to_string(removed_) + ".");
    require(initial_seen_, "SEN-Erstbeobachtung mit 1500 m fehlt.");
    require(changed_seen_, "SEN-Änderungsbenachrichtigung mit 1600 m fehlt.");
    const auto views = workspace_->snapshot();
    require(views.size() == 1, "Es muss eine eigene Entität erhalten bleiben.");
    const auto& view = views.front();
    require(view.observed.altitude_msl_m.value == 1800, "Letzte SEN-Beobachtung: Höhe 1800 m fehlt.");
    require(view.observed.course_over_ground_deg.value == 95, "Letzte SEN-Beobachtung: Kurs 95 Grad fehlt.");
    require(view.observed.ground_speed_mps.value == 210, "Letzte SEN-Beobachtung: Geschwindigkeit 210 m/s fehlt.");
    require(view.observed.altitude_msl_m.state == sim::presentation::ValueState::Stale,
            "Nach SEN-Quellenverlust muss die letzte Beobachtung als veraltet erhalten bleiben.");
    if (!view.plan)
    {
      throw std::runtime_error("Die getrennte Planung fehlt.");
    }
    require(view.plan->motion.altitude_msl_m == 1200, "Die Planungshöhe muss unabhängig von SEN bei 1200 m bleiben.");
  }

private:
  std::thread::id owner_ = std::this_thread::get_id();
  std::shared_ptr<sim::application::MotionWorkspace> workspace_;
  sim::application::MotionApplication application_;
  unsigned discovered_{}, removed_{};
  bool initial_seen_{}, changed_seen_{}, finished_{};
};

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
    if (args.size() != 2)
    {
      throw std::invalid_argument("Pfad zum SEN-Testplugin fehlt.");
    }
    QPluginLoader loader(args.at(1));
    const auto& fixture = load_fixture(loader);
    Receiver receiver;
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
    std::cout << "PASS: embedded SEN discovery/update/removal; separate SEN producer/reader; "
                 "own values delivered in Qt thread; planning separate\n";
    return 0;
  }
  catch (const std::exception& error)
  {
    std::cerr << error.what() << '\n';
    return 1;
  }
}
