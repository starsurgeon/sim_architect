#include "WorkspaceFields.hpp"

#include <QPointer>
#include <QThread>
#include <algorithm>
#include <atomic>
#include <limits>
#include <map>
#include <sim/qt_presentation/MotionWorkspaceModel.hpp>
#include <sim/qt_support/detail/TypedQueuedEventChannel.hpp>
#include <stdexcept>
#include <utility>

namespace sim::qt_presentation
{
namespace
{
void require_owner(const QObject& object)
{
  if (object.thread() != QThread::currentThread())
  {
    throw std::logic_error("Qt-Präsentationsmodell muss im erzeugenden Qt-Thread aufgerufen werden.");
  }
}

struct ViewPort
{
  ViewPort() = default;
  virtual ~ViewPort() = default;
  ViewPort(const ViewPort&) = delete;
  ViewPort& operator=(const ViewPort&) = delete;
  ViewPort(ViewPort&&) = delete;
  ViewPort& operator=(ViewPort&&) = delete;
  virtual bool publish(presentation::MotionWorkspaceView view) noexcept = 0;
};

using Channel = qt_support::detail::TypedQueuedEventChannel<presentation::MotionWorkspaceView, ViewPort>;
using Batch = std::vector<presentation::MotionWorkspaceView>;

class ViewSink final : public presentation::IMotionWorkspaceSink
{
public:
  explicit ViewSink(std::shared_ptr<Channel> channel)
    : channel_(std::move(channel))
  {}

  void on_motion_workspace_view(presentation::MotionWorkspaceView view) noexcept override
  {
    if (!channel_->publish(std::move(view)))
    {
      rejected_.store(true);
    }
  }

  [[nodiscard]] bool was_rejected() const noexcept
  {
    return rejected_.load();
  }

private:
  std::shared_ptr<Channel> channel_;
  std::atomic_bool rejected_{false};
};

struct Row
{
  std::string entity;
  std::uint64_t revision{};
  QString label;
  QVariantMap observed, planned, origin;
  bool has_plan{};
};

Row map_view(const presentation::MotionWorkspaceView& view)
{
  Row row{
    view.observed.entity.value,
    view.revision,
    detail::text(view.observed.label),
    detail::observed_fields(view.observed),
    detail::planned_fields(view.plan),
    {},
    view.plan.has_value(),
  };
  if (view.plan)
  {
    const auto& origin = view.plan->origin;
    row.origin = {
      {"catalog", detail::text(origin.catalog)},
      {"entry", detail::text(origin.entry)},
      {"revision", QString::number(origin.revision)},
    };
  }
  return row;
}
} // namespace

struct MotionWorkspaceModel::Impl
{
  MotionWorkspaceModel& model;
  const std::string run;
  std::vector<Row> rows;
  std::map<std::string, int> row_index;
  std::shared_ptr<Channel> channel;
  std::shared_ptr<ViewSink> sink;
  bool failed{}, finish_requested{}, completed{};

  Impl(MotionWorkspaceModel& owner, std::string run_id, std::size_t capacity)
    : model(owner)
    , run(std::move(run_id))
  {
    if (run.empty() || capacity == 0)
    {
      throw std::invalid_argument("Qt-Präsentationsmodell braucht Laufkennung und positive Kanalkapazität.");
    }
    channel = std::make_shared<Channel>(owner, capacity, [this](const Batch& batch, bool overflow) {
      if (overflow)
      {
        mark_failed();
        return;
      }
      deliver(batch);
    });
    sink = std::make_shared<ViewSink>(channel);
  }

  ~Impl()
  {
    channel->close();
  }

  Impl(const Impl&) = delete;
  Impl& operator=(const Impl&) = delete;
  Impl(Impl&&) = delete;
  Impl& operator=(Impl&&) = delete;

  void mark_failed()
  {
    if (!failed)
    {
      failed = true;
      channel->close();
      emit model.delivery_failed_changed();
    }
  }

  void upsert(const presentation::MotionWorkspaceView& view)
  {
    // Keine fachliche Neuberechnung. Fremde Läufe und alte Ansichten werden
    // nicht in diesen festen Anzeige-Lauf eingemischt.
    if (view.run != run || view.observed.run != run || view.observed.entity.value.empty() || view.revision == 0)
    {
      return;
    }
    const auto found = row_index.find(view.observed.entity.value);
    if (found != row_index.end() && view.revision <= rows.at(found->second).revision)
    {
      return;
    }
    auto mapped = map_view(view);
    if (found != row_index.end())
    {
      rows.at(found->second) = std::move(mapped);
      const auto index = model.index(found->second, 0);
      emit model.dataChanged(index,
                             index,
                             {
                               static_cast<int>(Role::LabelRole),
                               static_cast<int>(Role::ObservedRole),
                               static_cast<int>(Role::PlannedRole),
                               static_cast<int>(Role::HasPlanRole),
                               static_cast<int>(Role::PlanOriginRole),
                               static_cast<int>(Role::RevisionRole),
                             });
      return;
    }
    if (rows.size() >= static_cast<std::size_t>(std::numeric_limits<int>::max()))
    {
      throw std::overflow_error("Qt-Zeilenbereich ausgeschöpft.");
    }
    // Speicheraufbau vor beginInsertRows; Qt-Beobachter sehen ausschließlich
    // eine vollständig eingefügte Zeile zwischen dem Signalpaar.
    const auto row = static_cast<int>(rows.size());
    if (rows.size() == rows.capacity())
    {
      rows.reserve(std::max(std::size_t{16}, rows.capacity() * 2));
    }
    row_index.emplace(mapped.entity, row);
    model.beginInsertRows({}, row, row);
    rows.push_back(std::move(mapped));
    model.endInsertRows();
  }

  void deliver(const Batch& batch)
  {
    QPointer<MotionWorkspaceModel> target(&model);
    try
    {
      for (const auto& view : batch)
      {
        if (failed || completed)
        {
          return;
        }
        upsert(view);
        if (!target)
        {
          return;
        }
      }
    }
    catch (const std::exception&)
    {
      mark_failed(); // Keine Exception durch eine Qt-Eventloop weiterreichen.
    }
  }

  void complete(const Batch& pending)
  {
    QPointer<MotionWorkspaceModel> target(&model);
    deliver(pending);
    if (!target)
    {
      return;
    }
    if (sink->was_rejected())
    {
      mark_failed();
    }
    if (!target)
    {
      return;
    }
    completed = true;
    emit model.finished();
  }
};

MotionWorkspaceModel::MotionWorkspaceModel(std::string run, QObject* parent, std::size_t capacity)
  : QAbstractListModel(parent)
  , impl_(std::make_unique<Impl>(*this, std::move(run), capacity))
{}

MotionWorkspaceModel::~MotionWorkspaceModel()
{
  if (thread() != QThread::currentThread())
  {
    qFatal("Qt-Präsentationsmodell im falschen Thread zerstört");
  }
}

int MotionWorkspaceModel::rowCount(const QModelIndex& parent) const
{
  require_owner(*this);
  return parent.isValid() ? 0 : static_cast<int>(impl_->rows.size());
}

QVariant MotionWorkspaceModel::data(const QModelIndex& index, int role) const
{
  require_owner(*this);
  if (!index.isValid() || index.model() != this || index.column() != 0 || index.row() < 0 || index.row() >= rowCount())
  {
    return {};
  }
  const auto& row = impl_->rows.at(index.row());
  switch (role)
  {
  case static_cast<int>(Role::EntityIdRole):
    return detail::text(row.entity);
  case static_cast<int>(Role::RunIdRole):
    return run_id();
  case Qt::DisplayRole:
  case static_cast<int>(Role::LabelRole):
    return row.label;
  case static_cast<int>(Role::ObservedRole):
    return row.observed;
  case static_cast<int>(Role::PlannedRole):
    return row.planned;
  case static_cast<int>(Role::HasPlanRole):
    return row.has_plan;
  case static_cast<int>(Role::PlanOriginRole):
    return row.origin;
  case static_cast<int>(Role::RevisionRole):
    return QString::number(row.revision);
  default:
    return {};
  }
}

QHash<int, QByteArray> MotionWorkspaceModel::roleNames() const
{
  require_owner(*this);
  return {
    {static_cast<int>(Role::EntityIdRole), "entityId"},
    {static_cast<int>(Role::RunIdRole), "runId"},
    {static_cast<int>(Role::LabelRole), "label"},
    {static_cast<int>(Role::ObservedRole), "observed"},
    {static_cast<int>(Role::PlannedRole), "planned"},
    {static_cast<int>(Role::HasPlanRole), "hasPlan"},
    {static_cast<int>(Role::PlanOriginRole), "planOrigin"},
    {static_cast<int>(Role::RevisionRole), "revision"},
  };
}

QString MotionWorkspaceModel::run_id() const
{
  require_owner(*this);
  return detail::text(impl_->run);
}

bool MotionWorkspaceModel::delivery_failed() const
{
  require_owner(*this);
  return impl_->failed;
}

bool MotionWorkspaceModel::is_finished() const
{
  require_owner(*this);
  return impl_->completed;
}

std::shared_ptr<presentation::IMotionWorkspaceSink> MotionWorkspaceModel::sink() const
{
  require_owner(*this);
  return impl_->sink;
}

void MotionWorkspaceModel::finish()
{
  require_owner(*this);
  if (impl_->finish_requested)
  {
    return;
  }
  impl_->finish_requested = true;
  auto pending = impl_->channel->close_and_take();
  // Auch aus einem Qt-Modellsignal sicher einreihbar: kein reentranter Drain
  // innerhalb von begin/endInsertRows oder dataChanged.
  QMetaObject::invokeMethod(
    this,
    [this, pending = std::move(pending)]() mutable {
      impl_->complete(pending);
    },
    Qt::QueuedConnection);
}
} // namespace sim::qt_presentation
