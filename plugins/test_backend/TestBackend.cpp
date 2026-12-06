#include <QObject>
#include <chrono>
#include <condition_variable>
#include <mutex>
#include <sim/qt_plugin/BackendPlugin.hpp>
#include <thread>

namespace
{
class TestSession final : public sim::source::IBackendSession
{
public:
  explicit TestSession(sim::source::BackendConfig config)
    : config_(std::move(config))
    , owner(std::this_thread::get_id())
  {}

  TestSession(const TestSession&) = delete;
  TestSession& operator=(const TestSession&) = delete;
  TestSession(TestSession&&) = delete;
  TestSession& operator=(TestSession&&) = delete;

  ~TestSession() override
  {
    stop();
  }

  void start(std::shared_ptr<sim::source::IBackendEventSink> sink) override
  {
    require_owner();
    if (started_)
    {
      throw sim::source::BackendError("Test-Session bereits gestartet.");
    }
    started_ = true;
    if (config_.options.count("fail_start") != 0)
    {
      throw sim::source::BackendError("Absichtlicher Startfehler.");
    }
    sink_ = std::move(sink);
    if (config_.options.count("burst") != 0)
    {
      for (unsigned n = 0; n < 1000; ++n)
      {
        if (!diagnostic("test.burst", "Lasttest"))
        {
          break;
        }
      }
      return;
    }
    sink_->publish(sim::source::SourceStatus{
      config_.source,
      1,
      ++sequence_,
      sim::source::SourceState::Starting,
      "Test-Backend startet.",
    });
    // Dieser Datenquellen-Thread steht stellvertretend für fremde Callback-Threads, z.B. von SEN.
    // Er kennt weder QObject noch GUI. Nur eigene Wertnachrichten verlassen ihn.
    source_thread_ = std::thread([this] {
      sink_->publish(sim::source::SourceStatus{
        config_.source,
        1,
        ++sequence_,
        sim::source::SourceState::Ready,
        "Test-Backend bereit.",
      });
      std::unique_lock<std::mutex> lock(mutex_);
      while (!condition_.wait_for(lock, std::chrono::milliseconds(10), [this] {
        return stopping_;
      }))
      {
        lock.unlock();
        const bool accepted = diagnostic("test.heartbeat", "Nachricht aus echtem Datenquellen-Thread.");
        lock.lock();
        if (!accepted)
        {
          break;
        }
      }
    });
  }

  void stop() noexcept override
  {
    require_owner();
    {
      const std::scoped_lock lock(mutex_);
      stopping_ = true;
    }
    condition_.notify_all();
    // Vor der Session-Zerstörung garantiert kein laufender Datenquellen-Thread mehr.
    // Der Datenquellen-Thread wartet niemals auf einen Rückruf aus dem Empfängerthread.
    if (source_thread_.joinable())
    {
      source_thread_.join();
    }
    sink_.reset();
  }

private:
  void require_owner() const noexcept
  {
    if (owner != std::this_thread::get_id())
    {
      qFatal("TestSession im falschen Thread verwendet");
    }
  }

  bool diagnostic(const std::string& code, const std::string& detail)
  {
    const auto source =
      config_.options.count("invalid_source") != 0 ? sim::types::SourceId{"fremde-quelle"} : config_.source;
    return sink_->publish(sim::source::Diagnostic{source, 1, ++sequence_, sim::source::Severity::Info, code, detail});
  }

  sim::source::BackendConfig config_;
  const std::thread::id owner;
  std::shared_ptr<sim::source::IBackendEventSink> sink_;
  std::thread source_thread_;
  std::mutex mutex_;
  std::condition_variable condition_;
  std::uint64_t sequence_ = 0;
  bool started_ = false, stopping_ = false;
};

class TestBackendPlugin final : public QObject, public sim::source::IBackendFactory
{
  Q_OBJECT
  Q_PLUGIN_METADATA(IID SIM_BACKEND_FACTORY_IID FILE "backend.json")
  Q_INTERFACES(sim::source::IBackendFactory)
public:
  [[nodiscard]] sim::source::BackendDescriptor descriptor() const override
  {
    return {"sim.backend.test", "test"};
  }

  [[nodiscard]] std::unique_ptr<sim::source::IBackendSession>
  create(const sim::source::BackendConfig& config) const override
  {
    // Absichtlich keine QObject-Zustände anfassen: Die Factory lebt beim
    // Loader, diese reentrante Methode läuft im jeweiligen Backend-Thread.
    for (const auto& option : config.options)
    {
      if (option.first != "fail_start" && option.first != "burst" && option.first != "invalid_source")
      {
        throw sim::source::BackendError("Unbekannte Testoption.");
      }
    }
    return std::make_unique<TestSession>(config);
  }
};
} // namespace

#include "TestBackend.moc"
