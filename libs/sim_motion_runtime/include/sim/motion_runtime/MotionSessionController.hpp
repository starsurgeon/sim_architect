#ifndef SIM_MOTION_RUNTIME_SESSION_CONTROLLER_HPP
#define SIM_MOTION_RUNTIME_SESSION_CONTROLLER_HPP
#include <QObject>
#include <memory>
#include <sim/entities/MotionFeed.hpp>
#include <sim/qt_runtime/BackendSessionController.hpp>

namespace sim::motion_runtime
{
// Domain-spezifische Laufzeitbrücke. Qt gehört hierher, nicht in Fachwerte,
// Datenkern oder Präsentationsverträge. Alle Methoden gehören in den Owner-Thread.
// queue_capacity begrenzt den Bewegungskanal; Statusqueues nutzen ihren Standard.
class MotionSessionController final : public QObject
{
  Q_OBJECT
public:
  explicit MotionSessionController(qt_runtime::PluginCatalog& catalog,
                                   QObject* parent = nullptr,
                                   std::size_t queue_capacity = 4096);
  ~MotionSessionController() override;
  MotionSessionController(const MotionSessionController&) = delete;
  MotionSessionController& operator=(const MotionSessionController&) = delete;
  MotionSessionController(MotionSessionController&&) = delete;
  MotionSessionController& operator=(MotionSessionController&&) = delete;
  void start(const QString& plugin_file, const source::BackendConfig& config);
  void stop();
signals:
  void backend_events_ready(sim::source::EventBatch events);
  void motion_events_ready(sim::entities::MotionFeedBatch events);
  // Erst alle Schreiber stoppen/joinen, dann Restwerte und Quellenenden
  // zustellen, danach genau einmal finished(). Keine Datensignale danach.
  void finished(sim::source::SourceStatus terminal_status);

private:
  struct Impl;
  std::unique_ptr<Impl> impl_;
};
} // namespace sim::motion_runtime
Q_DECLARE_METATYPE(sim::entities::MotionFeedBatch)
#endif
