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

// Nur atomare Signale überschreiten hier den Thread. Der Aufrufer besitzt die
// Steuerung länger als Komponente und Kernel. Ein beendeter Reader startet nicht
// erneut; eine neue Anbindung benötigt einen neuen Quellenkontext.
// stopped bestätigt das Ende der Datenlieferung, nicht das Ende des SEN-Threads.
struct ReaderControl
{
  std::atomic_bool stop_requested{false};
  std::atomic_bool stopped{false};
};

std::unique_ptr<sen::kernel::Component> make_motion_reader(ReaderConfig config,
                                                           std::shared_ptr<entities::IMotionFeedSink> sink,
                                                           std::atomic_bool& rejected,
                                                           ReaderControl& control);
} // namespace sim::sen_demo::detail
#endif
