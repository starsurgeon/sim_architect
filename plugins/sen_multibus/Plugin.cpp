#include "FixturePluginApi.hpp"

namespace sim::sen_demo
{
class MultibusPlugin final : public QObject, public IMotionFixture
{
  Q_OBJECT
  Q_PLUGIN_METADATA(IID "org.simarchitect.tests.MotionFixture/1.0" FILE "sen-multibus.json")
  Q_INTERFACES(sim::sen_demo::IMotionFixture)
public:
  void run(const std::shared_ptr<entities::IMotionFeedSink>& sink) const override
  {
    run_multibus_fixture(sink);
  }
};
} // namespace sim::sen_demo

#include "Plugin.moc"
