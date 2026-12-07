#ifndef SIM_PRESENTATION_MOTION_VIEW_HPP
#define SIM_PRESENTATION_MOTION_VIEW_HPP
#include <cstdint>
#include <optional>
#include <sim/entities/Motion.hpp>
#include <string>
#include <vector>

namespace sim::presentation
{
enum class ValueState : std::uint8_t
{
  Unavailable,
  Available,
  Stale,
};

struct ValueOrigin
{
  types::SourceId source;
  types::SimulationTime observed_at;
};

inline bool operator==(const ValueOrigin& left, const ValueOrigin& right)
{
  return left.source.value == right.source.value && left.observed_at.run == right.observed_at.run &&
         left.observed_at.elapsed_ms == right.observed_at.elapsed_ms;
}

template <class T> struct PresentedValue
{
  std::optional<T> value;
  ValueState state{ValueState::Unavailable};
  std::optional<ValueOrigin> origin;
};

template <class T> bool operator==(const PresentedValue<T>& left, const PresentedValue<T>& right)
{
  return left.value == right.value && left.state == right.state && left.origin == right.origin;
}

// Eigenständiger, kopierbarer Lesestand. Keine Store-Referenzen, Quellensessions,
// FOM-Objekte oder Qt-Typen werden an die Präsentation weitergegeben.
struct EntityMotionView
{
  types::EntityId entity;
  std::string label;
  std::uint64_t revision{};
  PresentedValue<entities::GeoPosition> position_wgs84;
  PresentedValue<double> altitude_msl_m;
  PresentedValue<double> course_over_ground_deg;
  PresentedValue<double> ground_speed_mps;
};

class IMotionViewReader
{
public:
  IMotionViewReader() = default;
  virtual ~IMotionViewReader() = default;
  IMotionViewReader(const IMotionViewReader&) = delete;
  IMotionViewReader& operator=(const IMotionViewReader&) = delete;
  IMotionViewReader(IMotionViewReader&&) = delete;
  IMotionViewReader& operator=(IMotionViewReader&&) = delete;
  [[nodiscard]] virtual std::vector<EntityMotionView> snapshot() const = 0;
};

class IMotionViewSink
{
public:
  IMotionViewSink() = default;
  virtual ~IMotionViewSink() = default;
  IMotionViewSink(const IMotionViewSink&) = delete;
  IMotionViewSink& operator=(const IMotionViewSink&) = delete;
  IMotionViewSink(IMotionViewSink&&) = delete;
  IMotionViewSink& operator=(IMotionViewSink&&) = delete;
  // Synchrone Zustellung im Anwendungsthread, vollständiger neuer Lesestand.
  // Ein späterer Qt-Adapter übernimmt den Wert und stellt ihn im GUI-Thread zu.
  // Handler dürfen lesen, aber keine reentranten Änderungen am Kern auslösen.
  virtual void on_motion_view(EntityMotionView view) noexcept = 0;
};
} // namespace sim::presentation
#endif
