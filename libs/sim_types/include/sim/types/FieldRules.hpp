#ifndef SIM_TYPES_FIELD_RULES_HPP
#define SIM_TYPES_FIELD_RULES_HPP
#include <cmath>
#include <cstdint>
#include <string>
#include <string_view>

namespace sim::types
{
struct FieldDescription
{
  std::string_view name;
  std::string_view type;
  std::string_view unit;
};

struct GeoPosition
{
  double latitude_deg{};
  double longitude_deg{};
};

inline bool operator==(const GeoPosition& left, const GeoPosition& right)
{
  return left.latitude_deg == right.latitude_deg && left.longitude_deg == right.longitude_deg;
}

inline bool valid_position(const GeoPosition& value) noexcept
{
  return std::isfinite(value.latitude_deg) && std::isfinite(value.longitude_deg) && value.latitude_deg >= -90 &&
         value.latitude_deg <= 90 && value.longitude_deg >= -180 && value.longitude_deg <= 180;
}

// Kleine, unabhängig von einem Fachschema geprüfte Standardregeln. Fachlich
// besondere Regeln bleiben explizite Funktionen und werden nicht erraten.
inline bool finite_real(double value) noexcept
{
  return std::isfinite(value);
}
} // namespace sim::types
#endif
