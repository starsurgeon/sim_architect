#ifndef SIM_SEN_DEMO_MOTION_READER_HPP
#define SIM_SEN_DEMO_MOTION_READER_HPP
#include <atomic>
#include <memory>
#include <sim/entities/MotionFeed.hpp>
#include <string>

namespace sen::kernel
{
class Component;
}

namespace sim::sen_demo::detail
{
// Privates Integrationsdetail, kein Fachport und kein öffentliches Plugin-API.
// Busadresse und eigene Quellenidentität sind zwei verschiedene Angaben.
struct ReaderConfig
{
  std::string bus;
  types::SourceId source;
  types::SourceEpoch epoch{};
  std::string run;
};

std::unique_ptr<sen::kernel::Component>
make_motion_reader(ReaderConfig config, std::shared_ptr<entities::IMotionFeedSink> sink, std::atomic_bool& rejected);
} // namespace sim::sen_demo::detail
#endif
