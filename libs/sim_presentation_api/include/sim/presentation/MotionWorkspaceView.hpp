#ifndef SIM_PRESENTATION_MOTION_WORKSPACE_VIEW_HPP
#define SIM_PRESENTATION_MOTION_WORKSPACE_VIEW_HPP
#include <sim/entities/MotionPlan.hpp>
#include <sim/presentation/MotionView.hpp>

namespace sim::presentation
{
// Eigene Wertansicht. Die Revision gilt für Änderungen beider Rollen.
// Eine registrierte Identität mit leeren Beobachtungswerten bestätigt
// keine Existenz in der SE.
struct MotionWorkspaceView
{
  std::string run;
  EntityMotionView observed;
  std::optional<entities::MotionPlan> plan;
  std::uint64_t revision{};
};

class IMotionWorkspaceReader
{
public:
  IMotionWorkspaceReader() = default;
  virtual ~IMotionWorkspaceReader() = default;
  IMotionWorkspaceReader(const IMotionWorkspaceReader&) = delete;
  IMotionWorkspaceReader& operator=(const IMotionWorkspaceReader&) = delete;
  IMotionWorkspaceReader(IMotionWorkspaceReader&&) = delete;
  IMotionWorkspaceReader& operator=(IMotionWorkspaceReader&&) = delete;
  [[nodiscard]] virtual std::vector<MotionWorkspaceView> snapshot() const = 0;
};

class IMotionWorkspaceSink
{
public:
  IMotionWorkspaceSink() = default;
  virtual ~IMotionWorkspaceSink() = default;
  IMotionWorkspaceSink(const IMotionWorkspaceSink&) = delete;
  IMotionWorkspaceSink& operator=(const IMotionWorkspaceSink&) = delete;
  IMotionWorkspaceSink(IMotionWorkspaceSink&&) = delete;
  IMotionWorkspaceSink& operator=(IMotionWorkspaceSink&&) = delete;
  // Synchron im Anwendungsthread; lesen ist erlaubt. Mutierende Rückrufe
  // und entweichende Exceptions sind Vertragsverletzungen.
  virtual void on_motion_workspace_view(MotionWorkspaceView view) noexcept = 0;
};
} // namespace sim::presentation
#endif
