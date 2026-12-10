#include <QPointer>
#include <QThread>
#include <algorithm>
#include <atomic>
#include <map>
#include <sim/entities/MotionFeedSource.hpp>
#include <sim/motion_runtime/MotionSessionController.hpp>
#include <sim/qt_support/detail/TypedQueuedEventChannel.hpp>
#include <type_traits>
#include <utility>

namespace sim::motion_runtime
{
namespace
{
using Channel = qt_support::detail::TypedQueuedEventChannel<entities::MotionFeedEvent, entities::IMotionFeedSink>;

class RecordingSink final : public entities::IMotionFeedSink
{
public:
  explicit RecordingSink(std::shared_ptr<Channel> channel)
    : channel_(std::move(channel))
  {}

  bool publish(entities::MotionFeedEvent event) noexcept override
  {
    const bool accepted = channel_->publish(std::move(event));
    if (!accepted)
    {
      rejected_.store(true);
    }
    return accepted;
  }

  [[nodiscard]] bool was_rejected() const noexcept
  {
    return rejected_.load();
  }

private:
  std::atomic_bool rejected_{false};
  std::shared_ptr<Channel> channel_;
};

void require_owner(const QObject& object)
{
  if (object.thread() != QThread::currentThread())
  {
    throw source::BackendError("MotionSessionController muss aus seinem QObject-Thread aufgerufen werden.");
  }
}
} // namespace

struct MotionSessionController::Impl
{
  MotionSessionController* controller;
  qt_runtime::BackendSessionController backend;
  std::shared_ptr<Channel> channel;
  std::shared_ptr<RecordingSink> sink;
  std::map<std::string, types::SourceEpoch> active_sources;
  bool completed{};

  Impl(MotionSessionController& owner, qt_runtime::PluginCatalog& catalog, std::size_t capacity)
    : controller(&owner)
    , backend(catalog)
  {
    if (capacity == 0)
    {
      throw source::BackendError("Bewegungskanal braucht positive Kapazität.");
    }
    channel = std::make_shared<Channel>(owner, capacity, [this](entities::MotionFeedBatch batch, bool overflow) {
      if (overflow)
      {
        backend.stop(); // Asynchron; der GUI-/Anwendungsthread wartet nicht auf Schreiber.
      }
      deliver(std::move(batch));
    });
    sink = std::make_shared<RecordingSink>(channel);
    QObject::connect(
      &backend, &qt_runtime::BackendSessionController::events_ready, &owner, [this](source::EventBatch batch) {
        forward_status(std::move(batch));
      });
    QObject::connect(
      &backend, &qt_runtime::BackendSessionController::finished, &owner, [this](source::SourceStatus terminal) {
        finish(std::move(terminal));
      });
  }

  ~Impl()
  {
    // Abbruch durch Zerstörung verwirft Restdaten. Danach stoppt/joint der
    // Destruktor der generischen Steuerung die Session, bevor der Kontext endet.
    channel->close();
  }

  Impl(const Impl&) = delete;
  Impl& operator=(const Impl&) = delete;
  Impl(Impl&&) = delete;
  Impl& operator=(Impl&&) = delete;

  void forward_status(source::EventBatch batch) const
  {
    source::EventBatch nonterminal;
    for (auto& event : batch)
    {
      const auto* status = std::get_if<source::SourceStatus>(&event);
      if (status == nullptr ||
          (status->state != source::SourceState::Stopped && status->state != source::SourceState::Failed))
      {
        nonterminal.push_back(std::move(event));
      }
    }
    if (!nonterminal.empty())
    {
      emit controller->backend_events_ready(std::move(nonterminal));
    }
  }

  void track(const entities::MotionFeedEvent& event)
  {
    std::visit(
      [this](const auto& value) {
        using T = std::decay_t<decltype(value)>;
        if constexpr (std::is_same_v<T, entities::MotionSourceReady>)
        {
          // Nur Transportkontext: keine Objektkorrelation oder Feldauswahl hier.
          // Eine verspätete alte Epoch darf den aktuellen Abschluss nicht ersetzen.
          auto& epoch = active_sources[value.source.value];
          epoch = std::max(epoch, value.epoch);
        }
        else if constexpr (std::is_same_v<T, entities::MotionSourceLost>)
        {
          const auto found = active_sources.find(value.source.value);
          if (found != active_sources.end() && found->second == value.epoch)
          {
            active_sources.erase(found);
          }
        }
      },
      event);
  }

  void deliver(entities::MotionFeedBatch batch)
  {
    if (completed || batch.empty())
    {
      return;
    }
    for (const auto& event : batch)
    {
      track(event);
    }
    emit controller->motion_events_ready(std::move(batch));
  }

  void finish(source::SourceStatus terminal)
  {
    if (completed)
    {
      return;
    }
    // Der generische finished-Aufruf beweist bereits stop(), Join und
    // Session-Zerstörung. Niemand darf noch in diesen Kanal schreiben.
    // Sein 64er-Zustellbudget darf niemals Restdaten hinter finished verschieben.
    QPointer<MotionSessionController> target(controller);
    deliver(channel->close_and_take());
    if (!target)
    {
      return; // Ein direkter Empfänger darf seine Steuerung im Callback zerstören.
    }
    entities::MotionFeedBatch lost;
    for (const auto& active : active_sources)
    {
      lost.emplace_back(entities::MotionSourceLost{{active.first}, active.second});
    }
    deliver(std::move(lost)); // Auch Stop/Fehler beendet die verbliebene Datenversorgung.
    if (!target)
    {
      return;
    }
    if (sink->was_rejected())
    {
      terminal.state = source::SourceState::Failed;
      terminal.detail = "Bewegungskanal geschlossen oder überlastet; Datenversorgung beendet.";
    }
    completed = true;
    emit target->backend_events_ready({terminal});
    if (target)
    {
      emit target->finished(terminal);
    }
  }
};

MotionSessionController::MotionSessionController(qt_runtime::PluginCatalog& catalog,
                                                 QObject* parent,
                                                 std::size_t capacity)
  : QObject(parent)
  , impl_(std::make_unique<Impl>(*this, catalog, capacity))
{
  qRegisterMetaType<entities::MotionFeedBatch>();
}

MotionSessionController::~MotionSessionController()
{
  if (thread() != QThread::currentThread())
  {
    qFatal("MotionSessionController im falschen Thread zerstört");
  }
}

void MotionSessionController::start(const QString& file, const source::BackendConfig& config)
{
  require_owner(*this);
  // Nur ein eigener threadfähiger Port wird in den Session-Thread mitgenommen.
  // Die optionale Fähigkeit gehört zur Session, nicht zum QObject der Factory.
  impl_->backend.start(file, config, [sink = impl_->sink](source::IBackendSession& session) {
    auto* feed = dynamic_cast<entities::IMotionFeedSource*>(&session);
    if (feed == nullptr)
    {
      throw source::BackendError("Backend-Session unterstützt keinen typisierten Bewegungsport.");
    }
    feed->bind_motion_sink(sink);
  });
}

void MotionSessionController::stop()
{
  require_owner(*this);
  impl_->backend.stop();
}
} // namespace sim::motion_runtime
