#include <limits>
#include <sim/application/MotionWorkspace.hpp>
#include <sim/entities/MotionRules.hpp>
#include <stdexcept>
#include <utility>

namespace sim::application
{
MotionWorkspace::MotionWorkspace(std::string run, std::shared_ptr<presentation::IMotionWorkspaceSink> sink)
  : run_(std::move(run))
  , sink_(std::move(sink))
{
  if (run_.empty() || !sink_)
  {
    throw std::invalid_argument("Workspace braucht Laufkennung und Präsentationssenke.");
  }
}

void MotionWorkspace::require_owner() const
{
  if (thread_ != std::this_thread::get_id())
  {
    throw std::logic_error("Workspace gehört in seinen erzeugenden Anwendungsthread.");
  }
}

void MotionWorkspace::require_mutation() const
{
  require_owner();
  if (notifying_)
  {
    throw std::logic_error("Keine reentrante Änderung aus der Präsentationssenke.");
  }
}

void MotionWorkspace::on_motion_view(presentation::EntityMotionView view) noexcept
try
{
  // Der bestehende Beobachtungsport verlangt synchrone, nicht werfende
  // Callbacks im Anwendungsthread. Eine Verletzung ist ein Programmierfehler.
  if (thread_ != std::this_thread::get_id() || notifying_ || view.run != run_ || view.entity.value.empty() ||
      view.revision == 0)
  {
    std::terminate();
  }
  const auto found = views_.find(view.entity.value);
  if (found == views_.end())
  {
    const auto id = view.entity.value;
    const auto inserted = views_.emplace(id, presentation::MotionWorkspaceView{run_, std::move(view), {}, 1});
    notify(inserted.first->second);
    return;
  }
  auto& current = found->second;
  if (view.revision <= current.observed.revision)
  {
    return; // Alte/identische Zustellung verändert keine Ansicht.
  }
  if (current.revision == std::numeric_limits<std::uint64_t>::max())
  {
    std::terminate();
  }
  // Insbesondere bei Quellenverlust bleibt die Planungsrolle unberührt.
  current.observed = std::move(view);
  ++current.revision;
  notify(current);
}
catch (...)
{
  // Der bestehende Senkenvertrag ist noexcept. Auch ein fehlgeschlagener
  // Speicheraufbau darf diesen Callback nicht mit einer Exception verlassen.
  std::terminate();
}

entities::PlanResult MotionWorkspace::on_plan(entities::MotionPlan plan)
{
  require_mutation();
  using Result = entities::PlanResult;
  if (plan.target.run != run_)
  {
    return Result::WrongRun;
  }
  if (plan.target.entity.value.empty() || plan.origin.catalog.empty() || plan.origin.entry.empty() ||
      plan.origin.revision == 0 || !entities::MotionRules::valid_values(plan.motion))
  {
    return Result::InvalidPlan;
  }
  const auto found = views_.find(plan.target.entity.value);
  if (found == views_.end())
  {
    return Result::UnknownEntity;
  }
  auto& current = found->second;
  if (current.plan)
  {
    const auto& previous = current.plan->origin;
    if (previous.catalog != plan.origin.catalog || previous.entry != plan.origin.entry)
    {
      return Result::ConflictingOrigin; // Auswahl einer anderen Planung ist eine eigene Entscheidung.
    }
    if (plan.origin.revision <= previous.revision)
    {
      return Result::OutOfOrder;
    }
  }
  if (current.revision == std::numeric_limits<std::uint64_t>::max())
  {
    throw std::overflow_error("Workspace-Revision ausgeschöpft.");
  }
  current.plan = std::move(plan);
  ++current.revision;
  notify(current);
  return Result::Accepted;
}

std::vector<presentation::MotionWorkspaceView> MotionWorkspace::snapshot() const
{
  require_owner();
  std::vector<presentation::MotionWorkspaceView> result;
  result.reserve(views_.size());
  for (const auto& entry : views_)
  {
    result.push_back(entry.second);
  }
  return result;
}

void MotionWorkspace::notify(presentation::MotionWorkspaceView view)
{
  // Der Lesestand ist bereits aktualisiert, bevor die Senke ihn erhält.
  notifying_ = true;
  sink_->on_motion_workspace_view(std::move(view));
  notifying_ = false;
}
} // namespace sim::application
