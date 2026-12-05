#ifndef SIM_QT_BACKEND_RUNTIME_HPP
#define SIM_QT_BACKEND_RUNTIME_HPP
#include <QObject>
#include <QStringList>
#include <memory>
#include <sim/source/Backend.hpp>

namespace sim::qt_runtime
{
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
  friend class BackendRuntime;
  std::shared_ptr<detail::LoadedPlugin> load(const QString& file_name);
  struct Impl;
  std::unique_ptr<Impl> impl_;
};

// Diese Fassade lebt im Thread ihres Aufrufers, später typischerweise bei
// einer Anwendungssteuerung. Session und Producer laufen getrennt davon.
class BackendRuntime final : public QObject
{
  Q_OBJECT
public:
  explicit BackendRuntime(PluginCatalog& catalog, QObject* parent = nullptr, std::size_t queue_capacity = 4096);
  ~BackendRuntime() override;
  BackendRuntime(const BackendRuntime&) = delete;
  BackendRuntime& operator=(const BackendRuntime&) = delete;
  BackendRuntime(BackendRuntime&&) = delete;
  BackendRuntime& operator=(BackendRuntime&&) = delete;
  // Pro Runtime eine Session. Laden/Metadatenfehler werfen synchron;
  // Fehler beim Erzeugen/Starten der Session werden als Failed zugestellt.
  void start(const QString& plugin_file, const source::BackendConfig& config);
  // Asynchroner Auftrag. Erst finished() bestätigt die beendete Session.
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
