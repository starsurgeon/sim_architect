#ifndef SIM_QT_PRESENTATION_WORKSPACE_FIELDS_HPP
#define SIM_QT_PRESENTATION_WORKSPACE_FIELDS_HPP
#include <QVariantMap>
#include <sim/presentation/MotionWorkspaceView.hpp>
#include <string_view>
#include <type_traits>

namespace sim::qt_presentation::detail
{
inline QString text(std::string_view value)
{
  return QString::fromUtf8(value.data(), static_cast<qsizetype>(value.size()));
}

// Konvertierung pro Werttyp statt pro Feld. Neue Fachfelder werden allein
// durch die erzeugten Besucher unten abgebildet; eigene neue Typen brauchen
// dagegen eine bewusst festgelegte Darstellung.
template <class T> QVariant value(const T& item)
{
  if constexpr (std::is_same_v<T, types::GeoPosition>)
  {
    return QVariantMap{{"latitudeDeg", item.latitude_deg}, {"longitudeDeg", item.longitude_deg}};
  }
  else if constexpr (std::is_same_v<T, std::string>)
  {
    return text(item);
  }
  else if constexpr (std::is_same_v<T, std::int64_t>)
  {
    return QString::number(item); // Auch in QML oberhalb 2^53 exakt.
  }
  else if constexpr (std::is_enum_v<T>)
  {
    return static_cast<int>(item);
  }
  else
  {
    return QVariant::fromValue(item);
  }
}

template <class T> QVariant optional_value(const std::optional<T>& item)
{
  return item ? value(*item) : QVariant{};
}

inline QString state(presentation::ValueState item)
{
  switch (item)
  {
  case presentation::ValueState::Available:
    return "available";
  case presentation::ValueState::Stale:
    return "stale";
  default:
    return "unavailable";
  }
}

inline QVariantMap observed_fields(const presentation::EntityMotionView& view)
{
  QVariantMap result;
  presentation::MotionViewFields::visit_observed(view, [&](types::FieldDescription field, const auto& item) {
    QVariantMap mapped{
      {"value", optional_value(item.value)},
      {"state", state(item.state)},
      {"unit", text(field.unit)},
      {"type", text(field.type)},
    };
    if (item.origin)
    {
      mapped.insert("sourceId", text(item.origin->source.value));
      mapped.insert("observedAtMs", QString::number(item.origin->observed_at.elapsed_ms));
    }
    result.insert(text(field.name), mapped);
  });
  return result;
}

inline QVariantMap planned_fields(const std::optional<entities::MotionPlan>& plan)
{
  QVariantMap result;
  const entities::MotionState empty;
  presentation::MotionViewFields::visit_planned(
    plan ? plan->motion : empty, [&](types::FieldDescription field, const auto& item) {
      result.insert(
        text(field.name),
        QVariantMap{{"value", optional_value(item)}, {"unit", text(field.unit)}, {"type", text(field.type)}});
    });
  return result;
}
} // namespace sim::qt_presentation::detail
#endif
