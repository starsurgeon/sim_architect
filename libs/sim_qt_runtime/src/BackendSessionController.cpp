#include "QueuedEventChannel.hpp"

#include <QCoreApplication>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonObject>
#include <QPluginLoader>
#include <QPointer>
#include <QThread>
#include <map>
#include <sim/qt_runtime/BackendSessionController.hpp>
#include <type_traits>
#ifdef QT_STATIC
#error "Dynamische Backend-Plugins benötigen ein dynamisch gelinktes Qt (Conan: shared=True)."
#endif
#include <sim/qt_plugin/BackendPlugin.hpp>

namespace sim::qt_runtime
{
namespace
{
void require_owner(const QObject& object)
{
  if (object.thread() != QThread::currentThread())
  {
    throw source::BackendError("Session-Steuerung/Catalog muss aus seinem QObject-Thread aufgerufen werden.");
  }
}

QString canonical_file(const QString& path)
{
  const auto file = QFileInfo(path).canonicalFilePath();
  if (file.isEmpty())
  {
    throw source::BackendError("Plugin-Datei existiert nicht.");
  }
  return file;
}
} // namespace

namespace detail
{
struct LoadedPlugin
{
  explicit LoadedPlugin(const QString& file)
    : loader(file)
  {}

  // Der letzte Besitzer lebt im Loader-Thread. Controller-Leases halten die
  // Factory bis nach stop(), Session-Zerstörung und Thread-Join am Leben.
  ~LoadedPlugin()
  {
    loader.unload();
  }

  LoadedPlugin(const LoadedPlugin&) = delete;
  LoadedPlugin& operator=(const LoadedPlugin&) = delete;
  LoadedPlugin(LoadedPlugin&&) = delete;
  LoadedPlugin& operator=(LoadedPlugin&&) = delete;

  QPluginLoader loader;
  source::IBackendFactory* factory = nullptr;
};
} // namespace detail

struct PluginCatalog::Impl
{
  std::map<QString, std::shared_ptr<detail::LoadedPlugin>> plugins;
};

PluginCatalog::PluginCatalog(QObject* parent)
  : QObject(parent)
  , impl_(std::make_unique<Impl>())
{}

PluginCatalog::~PluginCatalog()
{
  if (thread() != QThread::currentThread())
  {
    qFatal("PluginCatalog im falschen Thread zerstört");
  }
}

PluginInfo PluginCatalog::inspect(const QString& file_name) const
{
  require_owner(*this);
  const auto file = canonical_file(file_name);
  const auto metadata = QPluginLoader(file).metaData();
  const auto data = metadata.value(QStringLiteral("MetaData")).toObject();
  if (metadata.value(QStringLiteral("IID")).toString() != QString::fromLatin1(SIM_BACKEND_FACTORY_IID) ||
      data.value(QStringLiteral("contractVersion")).toInt() != 1)
  {
    throw source::BackendError("Kein kompatibles Qt-Backend-Plugin (IID/Vertragsversion).");
  }
  PluginInfo info{
    file,
    data.value(QStringLiteral("pluginId")).toString(),
    data.value(QStringLiteral("backendKind")).toString(),
    {},
  };
  if (info.plugin_id.isEmpty() || info.backend_kind.isEmpty())
  {
    throw source::BackendError("Plugin-Metadaten enthalten keine ID/Backend-Art.");
  }
  for (const auto& item : data.value(QStringLiteral("capabilities")).toArray())
  {
    if (!item.isString())
    {
      throw source::BackendError("Ungültige Plugin-Capability.");
    }
    info.capabilities.push_back(item.toString());
  }
  return info;
}

std::shared_ptr<detail::LoadedPlugin> PluginCatalog::load(const QString& file_name)
{
  const auto info = inspect(file_name);
  const auto existing = impl_->plugins.find(info.file_name);
  if (existing != impl_->plugins.end())
  {
    return existing->second;
  }
  auto plugin = std::make_shared<detail::LoadedPlugin>(info.file_name);
  auto* root = plugin->loader.instance();
  if (root == nullptr)
  {
    throw source::BackendError(plugin->loader.errorString().toStdString());
  }
  plugin->factory = qobject_cast<source::IBackendFactory*>(root);
  if (plugin->factory == nullptr)
  {
    throw source::BackendError("Plugin implementiert IBackendFactory nicht.");
  }
  const auto descriptor = plugin->factory->descriptor();
  if (descriptor.plugin_id != info.plugin_id.toStdString() ||
      descriptor.backend_kind != info.backend_kind.toStdString())
  {
    throw source::BackendError("Factory und Plugin-Metadaten widersprechen sich.");
  }
  impl_->plugins.emplace(info.file_name, plugin);
  return plugin;
}

struct BackendSessionController::Impl
{
  BackendSessionController* controller;
  QPointer<PluginCatalog> catalog;
  QThread session_thread;
  QObject* session_context = nullptr;
  std::shared_ptr<detail::LoadedPlugin> plugin;
  // Beide Kanäle besitzen keinen Thread; ihr Zielobjekt legt den Zustellthread fest.
  std::shared_ptr<detail::QueuedEventChannel> source_events;      // Quelle -> Session-Prüfung.
  std::shared_ptr<detail::QueuedEventChannel> application_events; // Prüfung -> Anwendung.
  std::unique_ptr<source::IBackendSession> session;               // Nur Session-Ausführungsthread!
  source::BackendConfig config;
  SessionSetup setup;
  types::SourceEpoch epoch = 0;
  types::SourceSequence sequence = 0;
  bool used = false;               // Nur Thread der Backend-Steuerung.
  bool completed = false;          // Nur Session-Ausführungsthread.
  bool terminal_delivered = false; // Nur Thread der Backend-Steuerung.

  Impl(BackendSessionController& session_controller, PluginCatalog& plugins, std::size_t capacity)
    : controller(&session_controller)
    , catalog(&plugins)
  {
    require_owner(plugins);
    if (plugins.thread() != session_controller.thread() || capacity == 0)
    {
      throw source::BackendError(
        "Catalog/Session-Steuerung brauchen denselben Owner-Thread und eine positive Queue-Kapazität.");
    }
    session_context = new QObject;
    session_context->moveToThread(&session_thread);
    QObject::connect(&session_thread, &QThread::finished, session_context, &QObject::deleteLater);
    source_events = std::make_shared<detail::QueuedEventChannel>(
      *session_context, capacity, [this](source::EventBatch batch, bool overflow) {
        if (overflow)
        {
          finish(source::SourceState::Failed, "Eingangsqueue überlastet.");
        }
        else
        {
          forward(std::move(batch));
        }
      });
    application_events = std::make_shared<detail::QueuedEventChannel>(
      session_controller, capacity, [this](source::EventBatch batch, bool overflow) {
        if (terminal_delivered)
        {
          return;
        }
        if (overflow)
        {
          QMetaObject::invokeMethod(
            session_context,
            [this] {
              finish(source::SourceState::Failed, "Empfängerqueue überlastet.");
            },
            Qt::QueuedConnection);
        }
        else
        {
          emit controller->events_ready(std::move(batch));
        }
      });
    session_thread.start();
  }

  ~Impl() noexcept
  {
    // Keine Allokation für verworfene Restdaten im Destruktor. Ein Systemfehler
    // beim Shutdown ist nicht durch Weiterlaufen mit aktiven Threads heilbar.
    try
    {
      source_events->close();
      application_events->close();
      QMetaObject::invokeMethod(
        session_context,
        [this] {
          if (session)
          {
            session->stop();
            session.reset();
          }
          completed = true;
        },
        Qt::BlockingQueuedConnection);
      session_thread.quit();
      session_thread.wait();
    }
    catch (...)
    {
      qFatal("Session-Shutdown fehlgeschlagen");
    }
  }

  Impl(const Impl&) = delete;
  Impl& operator=(const Impl&) = delete;
  Impl(Impl&&) = delete;
  Impl& operator=(Impl&&) = delete;

  bool accept(source::BackendEvent& event)
  {
    return std::visit(
      [this](const auto& value) {
        if (epoch == 0)
        {
          epoch = value.epoch;
        }
        bool known_value = true;
        if constexpr (std::is_same_v<std::decay_t<decltype(value)>, source::SourceStatus>)
        {
          known_value = value.state <= source::SourceState::Failed;
        }
        else
        {
          known_value = value.severity <= source::Severity::Error && !value.code.empty();
        }
        const bool ok = known_value && value.source.value == config.source.value && value.epoch != 0 &&
                        value.epoch == epoch && value.sequence > sequence;
        if (ok)
        {
          sequence = value.sequence;
        }
        return ok;
      },
      event);
  }

  void forward(source::EventBatch batch)
  {
    if (completed)
    {
      return;
    }
    for (auto& event : batch)
    {
      if (!accept(event))
      {
        finish(source::SourceState::Failed, "Ungültige Quellennachricht (ID, Epoch, Sequenz oder Wert).");
        return;
      }
      if (const auto* status = std::get_if<source::SourceStatus>(&event);
          status != nullptr &&
          (status->state == source::SourceState::Failed || status->state == source::SourceState::Stopped))
      {
        finish(status->state, status->detail);
        return;
      }
      if (!application_events->publish(std::move(event)))
      {
        finish(source::SourceState::Failed, "Empfängerqueue geschlossen oder überlastet.");
        return;
      }
    }
  }

  void begin()
  {
    if (completed)
    {
      return;
    }
    try
    {
      session = plugin->factory->create(config);
      if (session == nullptr)
      {
        throw source::BackendError("Factory lieferte keine Session.");
      }
      if (setup)
      {
        setup(*session); // Noch keine Datenquellen gestartet; keine erste Meldung verpassen.
      }
      session->start(source_events);
    }
    catch (const std::exception& error)
    {
      finish(source::SourceState::Failed, error.what());
    }
    catch (...)
    {
      finish(source::SourceState::Failed, "Unbekannter Fehler beim Backend-Start.");
    }
  }

  void finish(source::SourceState state, std::string detail)
  {
    if (completed)
    {
      return;
    }
    completed = true;
    if (session)
    {
      session->stop();
      session.reset();
    }
    source_events->close_and_take();
    auto pending = application_events->close_and_take();
    source::SourceStatus terminal{config.source, epoch == 0 ? 1 : epoch, ++sequence, state, std::move(detail)};
    // Ein eigener, einmaliger Abschlussauftrag bleibt auch bei voller Datenqueue
    // zustellbar. Er läuft erst NACH dem Stoppen/Join der Datenquellen-Threads.
    QMetaObject::invokeMethod(
      controller,
      [this, pending = std::move(pending), terminal]() mutable {
        if (terminal_delivered)
        {
          return;
        }
        terminal_delivered = true;
        pending.emplace_back(terminal);
        QPointer<BackendSessionController> target(controller);
        emit target->events_ready(std::move(pending));
        if (target != nullptr)
        {
          emit target->finished(terminal);
        }
      },
      Qt::QueuedConnection);
  }
};

BackendSessionController::BackendSessionController(PluginCatalog& catalog, QObject* parent, std::size_t capacity)
  : QObject(parent)
{
  if (QCoreApplication::instance() == nullptr)
  {
    throw source::BackendError("Eine QCoreApplication wird benötigt.");
  }
  qRegisterMetaType<source::EventBatch>();
  qRegisterMetaType<source::SourceStatus>();
  impl_ = std::make_unique<Impl>(*this, catalog, capacity);
}

BackendSessionController::~BackendSessionController()
{
  if (thread() != QThread::currentThread())
  {
    qFatal("BackendSessionController im falschen Thread zerstört");
  }
}

void BackendSessionController::start(const QString& file, const source::BackendConfig& config)
{
  start(file, config, {});
}

void BackendSessionController::start(const QString& file, const source::BackendConfig& config, SessionSetup setup)
{
  require_owner(*this);
  if (impl_->used || !impl_->catalog || config.source.value.empty())
  {
    throw source::BackendError("Session-Steuerung bereits verwendet, Catalog beendet oder Quellen-ID leer.");
  }
  impl_->plugin = impl_->catalog->load(file);
  impl_->config = config;
  impl_->setup = std::move(setup);
  impl_->used = true;
  // Die Impl bleibt während ihres Destruktor-Joins gültig. Nicht über den
  // bereits zurückgesetzten unique_ptr der Steuerung zurückgreifen.
  QMetaObject::invokeMethod(
    impl_->session_context,
    [state = impl_.get()] {
      state->begin();
    },
    Qt::QueuedConnection);
}

void BackendSessionController::stop()
{
  require_owner(*this);
  if (!impl_->used)
  {
    return;
  }
  QMetaObject::invokeMethod(
    impl_->session_context,
    [state = impl_.get()] {
      state->finish(source::SourceState::Stopped, "Backend gestoppt.");
    },
    Qt::QueuedConnection);
}
} // namespace sim::qt_runtime
