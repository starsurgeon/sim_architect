#include <QObject>
#include <atomic>
#include <charconv>
#include <chrono>
#include <condition_variable>
#include <mutex>
#include <sim/entities/MotionFeedSource.hpp>
#include <sim/qt_plugin/BackendPlugin.hpp>
#include <thread>
#include <utility>

namespace
{
std::chrono::milliseconds configured_interval(const sim::source::BackendConfig& config)
{
  const auto found = config.options.find("interval_ms");
  if (found == config.options.end())
  {
    return std::chrono::milliseconds{0};
  }
  unsigned value{};
  const auto& text = found->second;
  // from_chars erwartet ein halboffenes Zeigerintervall. Die Grenze bleibt
  // innerhalb derselben zusammenhängenden std::string-Speicherung.
  // NOLINTNEXTLINE(cppcoreguidelines-pro-bounds-pointer-arithmetic)
  const auto* end = text.data() + text.size();
  const auto result = std::from_chars(text.data(), end, value);
  if (result.ec != std::errc{} || result.ptr != end || value > 1000)
  {
    throw sim::source::BackendError("Testintervall muss zwischen 0 und 1000 ms liegen.");
  }
  return std::chrono::milliseconds{value};
}

class MotionTestSession final : public sim::source::IBackendSession, public sim::entities::IMotionFeedSource
{
public:
  explicit MotionTestSession(sim::source::BackendConfig config)
    : config_(std::move(config))
    , delay(configured_interval(config_))
  {}

  ~MotionTestSession() override
  {
    stop();
  }

  MotionTestSession(const MotionTestSession&) = delete;
  MotionTestSession& operator=(const MotionTestSession&) = delete;
  MotionTestSession(MotionTestSession&&) = delete;
  MotionTestSession& operator=(MotionTestSession&&) = delete;

  void bind_motion_sink(std::shared_ptr<sim::entities::IMotionFeedSink> sink) override
  {
    require_owner();
    if (started_ || motion_sink_ || !sink)
    {
      throw sim::source::BackendError("Bewegungsport muss einmal vor start() gebunden werden.");
    }
    motion_sink_ = std::move(sink);
  }

  void start(std::shared_ptr<sim::source::IBackendEventSink> sink) override
  {
    require_owner();
    if (started_ || !motion_sink_)
    {
      throw sim::source::BackendError("Start ohne gebundenen Bewegungsport oder mehrfacher Start.");
    }
    started_ = true;
    status_sink_ = std::move(sink);
    if (config_.options.count("fail_start") != 0)
    {
      publish_begin();
      publish_observation(1);
      throw sim::source::BackendError("Absichtlicher Startfehler nach ersten Bewegungswerten.");
    }
    status(sim::source::SourceState::Ready, "Bewegungs-Testbackend bereit.");
    // Der Quellen-Thread kennt keinen Qt-Empfänger und wartet niemals auf ihn.
    source_thread_ = std::thread([this] {
      try
      {
        produce();
        status(sim::source::SourceState::Stopped, "Endlicher Bewegungstest beendet.");
      }
      catch (const std::exception& error)
      {
        status(sim::source::SourceState::Failed, error.what());
      }
    });
  }

  void stop() noexcept override
  {
    require_owner();
    {
      const std::scoped_lock lock(mutex_);
      stopping_.store(true);
    }
    condition_.notify_all();
    if (source_thread_.joinable())
    {
      source_thread_.join();
    }
    status_sink_.reset();
    motion_sink_.reset();
  }

private:
  void require_owner() const noexcept
  {
    if (owner != std::this_thread::get_id())
    {
      qFatal("MotionTestSession im falschen Session-Ausführungsthread");
    }
  }

  [[nodiscard]] sim::types::SourceObjectKey object_key() const
  {
    return {{config_.source.value + ".motion"}, 1, "test-aircraft", 1};
  }

  bool publish_begin()
  {
    const auto key = object_key();
    return motion_sink_->publish(sim::entities::MotionSourceReady{key.source, key.epoch}) &&
           motion_sink_->publish(sim::entities::MotionObjectDiscovered{key, "Test aircraft"});
  }

  bool publish_observation(std::uint64_t sequence)
  {
    sim::entities::MotionObservation value{
      object_key(),
      sequence,
      {
        config_.options.count("run") != 0 ? config_.options.at("run") : "motion-session-run",
        static_cast<std::int64_t>(sequence * 20),
      },
      {},
    };
    value.motion.altitude_msl_m = 1500 + static_cast<double>(sequence);
    value.motion.course_over_ground_deg = 95;
    value.motion.ground_speed_mps = 210;
    return motion_sink_->publish(std::move(value));
  }

  void produce()
  {
    if (!publish_begin())
    {
      return;
    }
    // Mehr als ein Zustellbudget: finished darf die restlichen Werte nicht überholen.
    for (std::uint64_t sequence = 1; sequence <= 70 && !stopping_.load(); ++sequence)
    {
      if (!publish_observation(sequence))
      {
        return;
      }
      if (delay.count() != 0)
      {
        // Nur die Demo wird zeitlich sichtbar gemacht. Auch während dieser
        // Pause weckt stop() die Quelle sofort; kein Warten auf die GUI.
        std::unique_lock<std::mutex> lock(mutex_);
        if (condition_.wait_for(lock, delay, [this] {
              return stopping_.load();
            }))
        {
          break;
        }
      }
    }
    if (config_.options.count("hold") != 0)
    {
      std::unique_lock<std::mutex> lock(mutex_);
      condition_.wait(lock, [this] {
        return stopping_.load();
      });
    }
    if (config_.options.count("omit_lost") == 0)
    {
      const auto key = object_key();
      motion_sink_->publish(sim::entities::MotionSourceLost{key.source, key.epoch});
    }
  }

  void status(sim::source::SourceState state, const std::string& detail)
  {
    status_sink_->publish(sim::source::SourceStatus{config_.source, 1, ++status_sequence_, state, detail});
  }

  sim::source::BackendConfig config_;
  const std::chrono::milliseconds delay;
  const std::thread::id owner = std::this_thread::get_id();
  std::shared_ptr<sim::source::IBackendEventSink> status_sink_;
  std::shared_ptr<sim::entities::IMotionFeedSink> motion_sink_;
  std::thread source_thread_;
  std::atomic_bool stopping_{false};
  std::mutex mutex_;
  std::condition_variable condition_;
  std::uint64_t status_sequence_{};
  bool started_{};
};

class MotionTestPlugin final : public QObject, public sim::source::IBackendFactory
{
  Q_OBJECT
  Q_PLUGIN_METADATA(IID SIM_BACKEND_FACTORY_IID FILE "motion-test.json")
  Q_INTERFACES(sim::source::IBackendFactory)
public:
  [[nodiscard]] sim::source::BackendDescriptor descriptor() const override
  {
    return {"sim.backend.motion-test", "motion-test"};
  }

  [[nodiscard]] std::unique_ptr<sim::source::IBackendSession>
  create(const sim::source::BackendConfig& config) const override
  {
    for (const auto& option : config.options)
    {
      if (option.first != "hold" && option.first != "fail_start" && option.first != "omit_lost" &&
          option.first != "run" && option.first != "interval_ms")
      {
        throw sim::source::BackendError("Unbekannte Bewegungs-Testoption.");
      }
      if (option.first == "run" && option.second.empty())
      {
        throw sim::source::BackendError("Testlaufkennung darf nicht leer sein.");
      }
    }
    return std::make_unique<MotionTestSession>(config);
  }
};
} // namespace

#include "Plugin.moc"
