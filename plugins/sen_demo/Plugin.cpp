#include "FixturePluginApi.hpp"

namespace sim::sen_demo
{
class FixturePlugin final : public QObject, public IMotionFixture
{
  Q_OBJECT
  Q_PLUGIN_METADATA(IID "org.simarchitect.tests.MotionFixture/1.0" FILE "sen-demo.json")
  Q_INTERFACES(sim::sen_demo::IMotionFixture)
public:
  void run(const std::shared_ptr<entities::IMotionFeedSink>& sink) const override
  {
    // Kein QObject-Zustand im Worker: jeder Aufruf baut seinen eigenen Kernel.
    run_motion_fixture(sink);
  }
};
} // namespace sim::sen_demo

#include "Plugin.moc"
