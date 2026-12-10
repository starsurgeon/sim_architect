#include <QObject>
#include <sim/entities/MotionFeedSource.hpp>
#include <sim/qt_plugin/BackendPlugin.hpp>
#include <sim/sen_demo/Fixture.hpp>
#include <thread>
#include <utility>

namespace
{
// Reguläre Session mit einem endlichen SEN-Testlauf. Die zukünftige reale
// SE-Anbindung braucht zusätzlich einen kooperativen Live-Stop und Produkt-FOMs.
class SenSession final : public sim::source::IBackendSession, public sim::entities::IMotionFeedSource
{
public:
  explicit SenSession(sim::source::BackendConfig config)
    : config_(std::move(config))
  {}

  ~SenSession() override
  {
    stop();
  }

  SenSession(const SenSession&) = delete;
  SenSession& operator=(const SenSession&) = delete;
  SenSession(SenSession&&) = delete;
  SenSession& operator=(SenSession&&) = delete;

  void bind_motion_sink(std::shared_ptr<sim::entities::IMotionFeedSink> sink) override
  {
    require_owner();
    if (started_ || motion_sink_ || !sink)
    {
      throw sim::source::BackendError("SEN-Bewegungsport muss einmal vor start() gebunden werden.");
    }
    motion_sink_ = std::move(sink);
  }

  void start(std::shared_ptr<sim::source::IBackendEventSink> sink) override
  {
    require_owner();
    if (started_ || !motion_sink_)
    {
      throw sim::source::BackendError("SEN-Session mehrfach gestartet oder Bewegungsport fehlt.");
    }
    started_ = true;
    status_sink_ = std::move(sink);
    status(sim::source::SourceState::Ready, "Endliche SEN-Testsession bereit.");
    worker_ = std::thread([this] {
      try
      {
        const auto mode = config_.options.find("mode");
        if (mode != config_.options.end() && mode->second == "single")
        {
          sim::sen_demo::run_motion_fixture(motion_sink_);
        }
        else
        {
          sim::sen_demo::run_multibus_fixture(motion_sink_);
        }
        status(sim::source::SourceState::Stopped, "SEN-Testsession beendet.");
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
    // Die virtuelle Fixture endet nach einer festen Schrittzahl und wartet
    // nicht auf Qt. Für eine Live-SE darf dieser Join keine Stopplogik ersetzen.
    if (worker_.joinable())
    {
      worker_.join();
    }
    status_sink_.reset();
    motion_sink_.reset();
  }

private:
  void require_owner() const noexcept
  {
    if (owner != std::this_thread::get_id())
    {
      qFatal("SenSession im falschen Session-Ausführungsthread");
    }
  }

  void status(sim::source::SourceState state, const std::string& detail)
  {
    status_sink_->publish(sim::source::SourceStatus{config_.source, 1, ++sequence_, state, detail});
  }

  sim::source::BackendConfig config_;
  const std::thread::id owner = std::this_thread::get_id();
  std::shared_ptr<sim::source::IBackendEventSink> status_sink_;
  std::shared_ptr<sim::entities::IMotionFeedSink> motion_sink_;
  std::thread worker_;
  std::uint64_t sequence_{};
  bool started_{};
};

class SenSessionPlugin final : public QObject, public sim::source::IBackendFactory
{
  Q_OBJECT
  Q_PLUGIN_METADATA(IID SIM_BACKEND_FACTORY_IID FILE "sen-session.json")
  Q_INTERFACES(sim::source::IBackendFactory)
public:
  [[nodiscard]] sim::source::BackendDescriptor descriptor() const override
  {
    return {"sim.sen.session-fixture", "sen-test-session"};
  }

  [[nodiscard]] std::unique_ptr<sim::source::IBackendSession>
  create(const sim::source::BackendConfig& config) const override
  {
    for (const auto& option : config.options)
    {
      if (option.first != "mode" || (option.second != "single" && option.second != "multibus"))
      {
        throw sim::source::BackendError("SEN-Testsession unterstützt nur mode=single oder mode=multibus.");
      }
    }
    return std::make_unique<SenSession>(config);
  }
};
} // namespace

#include "Plugin.moc"
