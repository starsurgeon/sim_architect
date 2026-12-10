#ifndef SIM_MOTION_SESSION_SCENARIO_HPP
#define SIM_MOTION_SESSION_SCENARIO_HPP
#include <QEventLoop>
#include <QThread>
#include <QTimer>
#include <sim/application/MotionApplication.hpp>
#include <sim/application/MotionWorkspace.hpp>
#include <sim/motion_runtime/MotionSessionController.hpp>
#include <stdexcept>
#include <type_traits>

namespace sim::motion_probe
{
inline void require(bool condition, const char* message)
{
  if (!condition)
  {
    throw std::runtime_error(message);
  }
}

struct ViewSink final : presentation::IMotionWorkspaceSink
{
  void on_motion_workspace_view(presentation::MotionWorkspaceView /*view*/) noexcept override {}
};

struct Options
{
  std::map<std::string, std::string> backend;
  std::size_t capacity{4096};
  bool stop_on_first_value{};
  bool defer_delivery{};
};

struct Result
{
  source::SourceStatus terminal;
  presentation::MotionWorkspaceView view;
  unsigned observations{}, lost{}, finished{}, terminal_events{};
  bool correct_thread{true}, late_event{}, timed_out{}, monotonic{true};
  std::uint64_t last_sequence{};
  std::string error;
};

// Ausführbare Integration und Prüforakel; nicht Bestandteil der SDK.
// Diese ausdrückliche Zuordnung einer Demo-Entität ist keine Produktkorrelation.
class Scenario final
{
public:
  Scenario(qt_runtime::PluginCatalog& catalog, Options options)
    : controller_(catalog, nullptr, options.capacity)
    , workspace_(std::make_shared<application::MotionWorkspace>("motion-session-run", std::make_shared<ViewSink>()))
    , application_("motion-session-run", workspace_)
    , options_(std::move(options))
  {
    application_.register_entity({"aircraft"}, "Integration aircraft");
    entities::MotionPlan plan{{"motion-session-run", {"aircraft"}}, {"demo-catalog", "aircraft-plan", 1}, {}};
    plan.motion.altitude_msl_m = 1200;
    require(workspace_->on_plan(plan) == entities::PlanResult::Accepted, "Planung fehlt.");
    connect_signals();
  }

  Result run(const QString& plugin)
  {
    controller_.start(plugin, {{"session"}, options_.backend});
    if (options_.defer_delivery)
    {
      // Absichtlicher Test-Rückstau. Produktion/Shutdown dürfen nicht auf GUI warten.
      QThread::msleep(150);
    }
    timeout_.start(3000);
    loop_.exec();
    result_.view = workspace_->snapshot().front();
    return result_;
  }

private:
  void connect_signals()
  {
    using Controller = motion_runtime::MotionSessionController;
    QObject::connect(&controller_, &Controller::motion_events_ready, &loop_, [this](entities::MotionFeedBatch batch) {
      result_.correct_thread = result_.correct_thread && QThread::currentThread() == controller_.thread();
      result_.late_event = result_.late_event || result_.finished != 0;
      try
      {
        for (auto& event : batch)
        {
          accept(std::move(event));
        }
      }
      catch (const std::exception& error)
      {
        result_.error = error.what();
        controller_.stop(); // Keine Exception durch einen Qt-Handler reichen.
      }
    });
    QObject::connect(&controller_, &Controller::backend_events_ready, &loop_, [this](const source::EventBatch& batch) {
      result_.late_event = result_.late_event || result_.finished != 0;
      for (const auto& event : batch)
      {
        if (const auto* status = std::get_if<source::SourceStatus>(&event);
            status && (status->state == source::SourceState::Stopped || status->state == source::SourceState::Failed))
        {
          ++result_.terminal_events;
          result_.terminal = *status;
        }
      }
    });
    QObject::connect(&controller_, &Controller::finished, &loop_, [this](const source::SourceStatus& terminal) {
      if (result_.terminal.state != terminal.state)
      {
        result_.error = "Abschlussereignis und finished widersprechen sich.";
      }
      result_.terminal = terminal;
      ++result_.finished;
      QTimer::singleShot(25, &loop_, &QEventLoop::quit); // Späte Datensignale sichtbar machen.
    });
    timeout_.setSingleShot(true);
    QObject::connect(&timeout_, &QTimer::timeout, &loop_, [this] {
      result_.timed_out = true;
      loop_.quit();
    });
  }

  void accept(entities::MotionFeedEvent event)
  {
    std::visit(
      [this](auto&& value) {
        using T = std::decay_t<decltype(value)>;
        if constexpr (std::is_same_v<T, entities::MotionSourceReady>)
        {
          application_.begin_source(value.source, value.epoch);
        }
        else if constexpr (std::is_same_v<T, entities::MotionObjectDiscovered>)
        {
          application_.bind_object(value.key, {"aircraft"}, 100);
        }
        else if constexpr (std::is_same_v<T, entities::MotionObservation>)
        {
          result_.monotonic = result_.monotonic && value.sequence > result_.last_sequence;
          result_.last_sequence = value.sequence;
          require(application_.on_motion(std::forward<decltype(value)>(value)) == entities::ObservationResult::Accepted,
                  "Beobachtung abgewiesen.");
          ++result_.observations;
          if (options_.stop_on_first_value)
          {
            controller_.stop();
          }
        }
        else if constexpr (std::is_same_v<T, entities::MotionObjectRemoved>)
        {
          application_.remove_object(value.key);
        }
        else
        {
          application_.disconnect_source(value.source, value.epoch);
          ++result_.lost;
        }
      },
      std::move(event));
  }

  QEventLoop loop_;
  motion_runtime::MotionSessionController controller_;
  std::shared_ptr<application::MotionWorkspace> workspace_;
  application::MotionApplication application_;
  Options options_;
  Result result_;
  QTimer timeout_;
};

inline void verify_common(const Result& result)
{
  require(!result.timed_out, "Session-Timeout.");
  require(result.error.empty(), "Fehler im fachlichen Empfänger.");
  require(result.finished == 1 && result.terminal_events == 1, "Genau ein konsistenter Abschluss erwartet.");
  require(result.correct_thread && !result.late_event && result.monotonic, "Thread/Reihenfolge/Abschluss verletzt.");
  require(result.view.plan.has_value(), "Getrennte Planung wurde entfernt.");
  if (result.view.plan)
  {
    require(result.view.plan->motion.altitude_msl_m == 1200, "Planung wurde durch Live-Werte überschrieben.");
  }
}
} // namespace sim::motion_probe
#endif
