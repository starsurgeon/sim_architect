#include "DemoSession.hpp"

#include <QDebug>
#include <filesystem>
#include <sim/application/MotionApplication.hpp>
#include <sim/application/MotionWorkspace.hpp>
#include <sim/catalog/ScenarioCatalog.hpp>
#include <sim/motion_runtime/MotionSessionController.hpp>
#include <sim/qt_presentation/MotionWorkspaceModel.hpp>
#include <type_traits>

namespace sim::studio
{
namespace
{
void accept(application::MotionApplication& core, const types::EntityId& entity, entities::MotionFeedEvent event)
{
  std::visit(
    [&](auto&& value) {
      using T = std::decay_t<decltype(value)>;
      if constexpr (std::is_same_v<T, entities::MotionSourceReady>)
      {
        core.begin_source(value.source, value.epoch);
      }
      else if constexpr (std::is_same_v<T, entities::MotionObjectDiscovered>)
      {
        // Ausschließlich die vereinbarte Demo-Bindung. Andere Katalogeinträge
        // bleiben Planung und erhalten dadurch keine erfundenen Beobachtungen.
        if (value.key.object_id != "test-aircraft")
        {
          throw std::runtime_error("Unbekannte Demo-Bindung.");
        }
        core.bind_object(value.key, entity, 100);
      }
      else if constexpr (std::is_same_v<T, entities::MotionObservation>)
      {
        if (core.on_motion(std::forward<decltype(value)>(value)) != entities::ObservationResult::Accepted)
        {
          throw std::runtime_error("Demo-Beobachtung abgewiesen.");
        }
      }
      else if constexpr (std::is_same_v<T, entities::MotionObjectRemoved>)
      {
        core.remove_object(value.key);
      }
      else
      {
        core.disconnect_source(value.source, value.epoch);
      }
    },
    std::move(event));
}

struct DemoRun
{
  // Umgekehrte Zerstörungsreihenfolge: erst Schreiber/Runtime, dann Kern und
  // zuletzt Anzeige. Der neue Lauf erhält neue Revisions-/Quellenkontexte.
  qt_presentation::MotionWorkspaceModel model;
  std::shared_ptr<application::MotionWorkspace> workspace;
  application::MotionApplication core;
  motion_runtime::MotionSessionController backend;
  bool started{};

  DemoRun(const std::string& run, qt_runtime::PluginCatalog& catalog)
    : model(run)
    , workspace(std::make_shared<application::MotionWorkspace>(run, model.sink()))
    , core(run, workspace)
    , backend(catalog)
  {}
};
} // namespace

struct DemoSession::Impl
{
  DemoSession& owner;
  DemoOptions options;
  qt_runtime::PluginCatalog plugins;
  std::vector<catalog::CatalogEntry> entries;
  std::unique_ptr<DemoRun> run;
  bool active{}, closing{};
  QString status{"Bereit"}, error;

  Impl(DemoSession& session, DemoOptions config)
    : owner(session)
    , options(std::move(config))
    , entries(catalog::read_scenario_catalog(std::filesystem::u8path(options.catalog.toStdString())))
  {
    if (entries.empty())
    {
      throw std::invalid_argument("Der GUI-Demokatalog ist leer.");
    }
    create_run();
  }

  void fail(const std::string& detail)
  {
    qWarning().noquote() << QString::fromStdString(detail);
    error = "Die Demonstration wurde unterbrochen. Weitere Angaben stehen im Anwendungsprotokoll.";
    emit owner.state_changed();
  }

  void finish_model(const source::SourceStatus& terminal)
  {
    if (terminal.state != source::SourceState::Stopped)
    {
      fail(terminal.detail);
    }
    run->model.finish(); // Kern-Callbacks beendet; jetzt folgt die Qt-Anzeigebarriere.
  }

  void finished()
  {
    active = false;
    if (run->model.delivery_failed() && error.isEmpty())
    {
      fail("Qt-Anzeigekanal fehlgeschlagen.");
    }
    status = error.isEmpty() ? "Beendet · letzte Beobachtung veraltet" : "Demonstration unterbrochen";
    emit owner.state_changed();
    if (closing)
    {
      emit owner.close_ready();
    }
  }

  void create_run()
  {
    auto next = std::make_unique<DemoRun>(entries.front().plan.target.run, plugins);
    for (const auto& entry : entries)
    {
      next->core.register_entity(entry.plan.target.entity, entry.label);
      if (next->workspace->on_plan(entry.plan) != entities::PlanResult::Accepted)
      {
        throw std::runtime_error("Demo-Planung abgewiesen.");
      }
    }
    QObject::connect(&next->backend,
                     &motion_runtime::MotionSessionController::motion_events_ready,
                     &owner,
                     [this](entities::MotionFeedBatch batch) {
                       try
                       {
                         for (auto& event : batch)
                         {
                           accept(run->core, entries.front().plan.target.entity, std::move(event));
                         }
                       }
                       catch (const std::exception& failure)
                       {
                         fail(failure.what());
                         owner.stop_demo();
                       }
                     });
    QObject::connect(&next->backend,
                     &motion_runtime::MotionSessionController::finished,
                     &owner,
                     [this](const source::SourceStatus& terminal) {
                       finish_model(terminal);
                     });
    QObject::connect(&next->model, &qt_presentation::MotionWorkspaceModel::finished, &owner, [this] {
      finished();
    });
    QObject::connect(&next->model, &qt_presentation::MotionWorkspaceModel::delivery_failed_changed, &owner, [this] {
      fail("Qt-Anzeigekanal fehlgeschlagen.");
      owner.stop_demo();
    });
    run = std::move(next);
  }
};

DemoSession::DemoSession(DemoOptions options, QObject* parent)
  : QObject(parent)
  , impl_(std::make_unique<Impl>(*this, std::move(options)))
{}

DemoSession::~DemoSession() = default;

QAbstractItemModel* DemoSession::motion_model() const
{
  return &impl_->run->model;
}

bool DemoSession::running() const
{
  return impl_->active;
}

QString DemoSession::status_text() const
{
  return impl_->status;
}

QString DemoSession::error_text() const
{
  return impl_->error;
}

void DemoSession::start_demo()
{
  if (impl_->active || impl_->closing)
  {
    return;
  }
  try
  {
    if (impl_->run->started)
    {
      impl_->create_run();
      emit motion_model_changed();
    }
    impl_->run->started = true;
    impl_->active = true;
    impl_->error.clear();
    impl_->status = "Demonstration läuft";
    emit state_changed();
    if (impl_->plugins.inspect(impl_->options.plugin).backend_kind != "motion-test")
    {
      throw std::invalid_argument("Diese Composition Root erwartet das reguläre Bewegungs-Testbackend.");
    }
    impl_->run->backend.start(
      impl_->options.plugin,
      {
        {"studio-demo"},
        {{"run", impl_->entries.front().plan.target.run}, {"interval_ms", std::to_string(impl_->options.interval_ms)}},
      });
  }
  catch (const std::exception& failure)
  {
    impl_->fail(failure.what());
    impl_->run->model.finish(); // Laden scheiterte synchron; es gibt noch keine Backend-Schreiber.
  }
}

void DemoSession::stop_demo()
{
  if (impl_->active)
  {
    impl_->status = "Wird angehalten …";
    emit state_changed();
    impl_->run->backend.stop();
  }
}

void DemoSession::request_close()
{
  impl_->closing = true;
  if (impl_->active)
  {
    stop_demo();
  }
  else if (!impl_->run->model.is_finished())
  {
    impl_->run->model.finish();
  }
  else
  {
    emit close_ready();
  }
}
} // namespace sim::studio
