#ifndef SIM_QT_BACKEND_SESSION_CONTROLLER_HPP
#define SIM_QT_BACKEND_SESSION_CONTROLLER_HPP
#include <QObject>
#include <QStringList>
#include <functional>
#include <memory>
#include <sim/source/Backend.hpp>

namespace sim::qt_runtime
{
// Optionale Portverdrahtung im Session-Ausführungsthread. Sie darf nur eigene
// threadfähige Ports anbinden und keine GUI-/QObject-Zustände des Aufrufers lesen.
using SessionSetup = std::function<void(source::IBackendSession&)>;

struct PluginInfo
{
  QString file_name, plugin_id, backend_kind;
  QStringList capabilities;
};

namespace detail
{
struct LoadedPlugin;
}

class PluginCatalog final : public QObject
{
public:
  explicit PluginCatalog(QObject* parent = nullptr);
  ~PluginCatalog() override;
  PluginCatalog(const PluginCatalog&) = delete;
  PluginCatalog& operator=(const PluginCatalog&) = delete;
  PluginCatalog(PluginCatalog&&) = delete;
  PluginCatalog& operator=(PluginCatalog&&) = delete;
  // Liest eingebettete Metadaten, ohne die Plugin-Factory zu erzeugen.
  [[nodiscard]] PluginInfo inspect(const QString& file_name) const;

private:
  friend class BackendSessionController;
  std::shared_ptr<detail::LoadedPlugin> load(const QString& file_name);
  struct Impl;
  std::unique_ptr<Impl> impl_;
};

// Steuert genau eine Backend-Session und lebt im Thread der Anwendung, die
// das Objekt erzeugt (in der Probe: Hauptthread). Der eigene Session-Thread
// führt create/start/stop/Zerstörung aus; Datenquellen dürfen weitere Threads
// besitzen. Bibliotheksgrenzen legen keine zusätzliche Threadzahl fest.
class BackendSessionController final : public QObject
{
  Q_OBJECT
public:
  explicit BackendSessionController(PluginCatalog& catalog,
                                    QObject* parent = nullptr,
                                    std::size_t queue_capacity = 4096);
  ~BackendSessionController() override;
  BackendSessionController(const BackendSessionController&) = delete;
  BackendSessionController& operator=(const BackendSessionController&) = delete;
  BackendSessionController(BackendSessionController&&) = delete;
  BackendSessionController& operator=(BackendSessionController&&) = delete;
  // Pro Steuerung eine Session. Laden/Metadatenfehler werfen synchron;
  // Fehler beim Erzeugen/Starten der Session werden als Failed zugestellt.
  void start(const QString& plugin_file, const source::BackendConfig& config);
  // create -> setup -> start. Ein fehlender benötigter Fachport kann in setup
  // werfen und führt dann zu einem regulären Failed-Abschluss mit Shutdown.
  void start(const QString& plugin_file, const source::BackendConfig& config, SessionSetup setup);
  // Asynchroner Auftrag. Erst finished() bestätigt die beendete Session.
  // Der Destruktor wartet hingegen synchron auf Session und Ausführungsthread.
  void stop();
signals:
  // Nur eigene Werttypen. Diese Signale sind keine Schnittstelle zu QML:
  // Ein späterer Präsentationsadapter bildet sie auf eigene GUI-Modelle ab.
  void events_ready(sim::source::EventBatch events);
  void finished(sim::source::SourceStatus terminal_status);

private:
  struct Impl;
  std::unique_ptr<Impl> impl_;
};
} // namespace sim::qt_runtime
Q_DECLARE_METATYPE(sim::source::EventBatch)
Q_DECLARE_METATYPE(sim::source::SourceStatus)
#endif
