#ifndef SIM_EXAMPLES_SCRIPTED_MOTION_SOURCE_HPP
#define SIM_EXAMPLES_SCRIPTED_MOTION_SOURCE_HPP
#include <sim/entities/Motion.hpp>
#include <utility>

namespace sim::examples
{
// Deterministische Testquelle. Sie liefert genau dann einen Lesestand, wenn
// das Beispiel sie aufruft: kein eigener Thread und keine Echtzeit-Simulation.
class ScriptedMotionSource final
{
public:
  ScriptedMotionSource(types::SourceObjectKey key, std::string run)
    : key_(std::move(key))
    , run_(std::move(run))
  {}

  ScriptedMotionSource(const ScriptedMotionSource&) = delete;
  ScriptedMotionSource& operator=(const ScriptedMotionSource&) = delete;
  ScriptedMotionSource(ScriptedMotionSource&&) = delete;
  ScriptedMotionSource& operator=(ScriptedMotionSource&&) = delete;
  ~ScriptedMotionSource() = default;

  [[nodiscard]] entities::ObservationResult
  send(entities::IMotionObservationSink& sink, entities::MotionState state, std::int64_t elapsed_ms)
  {
    return sink.on_motion({key_, ++sequence_, {run_, elapsed_ms}, std::move(state)});
  }

private:
  types::SourceObjectKey key_;
  std::string run_;
  std::uint64_t sequence_ = 0;
};
} // namespace sim::examples
#endif
