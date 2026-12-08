#ifndef SIM_PRESENTATION_PRESENTED_VALUE_HPP
#define SIM_PRESENTATION_PRESENTED_VALUE_HPP
#include <cstdint>
#include <memory>
#include <optional>
#include <sim/types/Identity.hpp>
#include <sim/types/Source.hpp>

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
  // Felder derselben Beobachtung teilen unveränderliche Herkunftsdaten.
  // Die Herkunft besitzt eigene Werte und verweist nicht auf den Store.
  std::shared_ptr<const ValueOrigin> origin;
};

template <class T> bool operator==(const PresentedValue<T>& left, const PresentedValue<T>& right)
{
  const bool same_origin =
    (!left.origin && !right.origin) || (left.origin && right.origin && *left.origin == *right.origin);
  return left.value == right.value && left.state == right.state && same_origin;
}
} // namespace sim::presentation
#endif
