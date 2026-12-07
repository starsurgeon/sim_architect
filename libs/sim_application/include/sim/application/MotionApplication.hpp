// Erzeugt aus dem eigenen Schema. Änderungen in schemas/ pflegen.
#ifndef SIM_GENERATED_MOTIONAPPLICATION_HPP
#define SIM_GENERATED_MOTIONAPPLICATION_HPP
#include <memory>
#include <sim/application/ProjectionStatistics.hpp>
#include <sim/entities/Motion.hpp>
#include <sim/presentation/MotionView.hpp>

namespace sim::application
{
class MotionApplication final : public entities::IMotionObservationSink, public presentation::IMotionViewReader
{
public:
  MotionApplication(std::string run, std::shared_ptr<presentation::IMotionViewSink> sink);
  ~MotionApplication() override;
  MotionApplication(const MotionApplication&) = delete;
  MotionApplication& operator=(const MotionApplication&) = delete;
  MotionApplication(MotionApplication&&) = delete;
  MotionApplication& operator=(MotionApplication&&) = delete;
  void register_entity(const types::EntityId& entity, const std::string& label);
  void begin_source(const types::SourceId& source, types::SourceEpoch epoch);
  void bind_object(const types::SourceObjectKey& key, const types::EntityId& entity, int priority);
  void disconnect_source(const types::SourceId& source, types::SourceEpoch epoch);
  void remove_object(const types::SourceObjectKey& key);
  [[nodiscard]] entities::ObservationResult on_motion(entities::MotionObservation observation) override;
  [[nodiscard]] std::vector<presentation::EntityMotionView> snapshot() const override;
  [[nodiscard]] ProjectionStatistics statistics() const;

private:
  struct Impl;
  std::unique_ptr<Impl> impl_;
};
} // namespace sim::application
#endif
