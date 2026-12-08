#ifndef SIM_APPLICATION_MOTION_WORKSPACE_HPP
#define SIM_APPLICATION_MOTION_WORKSPACE_HPP
#include <map>
#include <memory>
#include <sim/presentation/MotionWorkspaceView.hpp>
#include <thread>

namespace sim::application
{
// Anwendungsfall UC-01: beide Informationsrollen an derselben eigenen
// Identität zusammen darstellen. Die Quellenprojektion bleibt ein eigener
// Baustein und liefert über IMotionViewSink ausschließlich Beobachtungen.
class MotionWorkspace final : public presentation::IMotionViewSink,
                              public entities::IMotionPlanSink,
                              public presentation::IMotionWorkspaceReader
{
public:
  MotionWorkspace(std::string run, std::shared_ptr<presentation::IMotionWorkspaceSink> sink);
  ~MotionWorkspace() override = default;
  MotionWorkspace(const MotionWorkspace&) = delete;
  MotionWorkspace& operator=(const MotionWorkspace&) = delete;
  MotionWorkspace(MotionWorkspace&&) = delete;
  MotionWorkspace& operator=(MotionWorkspace&&) = delete;

  void on_motion_view(presentation::EntityMotionView view) noexcept override;
  [[nodiscard]] entities::PlanResult on_plan(entities::MotionPlan plan) override;
  [[nodiscard]] std::vector<presentation::MotionWorkspaceView> snapshot() const override;

private:
  void require_owner() const;
  void require_mutation() const;
  void notify(presentation::MotionWorkspaceView view);

  std::string run_;
  std::shared_ptr<presentation::IMotionWorkspaceSink> sink_;
  std::map<std::string, presentation::MotionWorkspaceView> views_;
  std::thread::id thread_ = std::this_thread::get_id();
  bool notifying_ = false;
};
} // namespace sim::application
#endif
