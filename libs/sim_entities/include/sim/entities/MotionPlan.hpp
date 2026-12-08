#ifndef SIM_ENTITIES_MOTION_PLAN_HPP
#define SIM_ENTITIES_MOTION_PLAN_HPP
#include <sim/entities/MotionValues.hpp>
#include <sim/types/Identity.hpp>

namespace sim::entities
{
// Der Katalogstand wird als eigener Wert übernommen. Eine spätere Änderung
// der Datei verändert einen bereits übernommenen Plan nicht rückwirkend.
struct CatalogEntryRef
{
  std::string catalog;
  std::string entry;
  std::uint64_t revision{};
};

// Vollständiger geplanter Anfangslesestand, mit denselben fachlichen Größen
// wie die Beobachtung. Fehlend bedeutet: für diese Größe ist nichts geplant.
struct MotionPlan
{
  types::EntityRef target;
  CatalogEntryRef origin;
  MotionState motion;
};

enum class PlanResult : std::uint8_t
{
  Accepted,
  WrongRun,
  UnknownEntity,
  InvalidPlan,
  OutOfOrder,
  ConflictingOrigin,
};

class IMotionPlanSink
{
public:
  IMotionPlanSink() = default;
  virtual ~IMotionPlanSink() = default;
  IMotionPlanSink(const IMotionPlanSink&) = delete;
  IMotionPlanSink& operator=(const IMotionPlanSink&) = delete;
  IMotionPlanSink(IMotionPlanSink&&) = delete;
  IMotionPlanSink& operator=(IMotionPlanSink&&) = delete;
  // Synchron im Anwendungsthread. Der Port erzeugt kein SE-Objekt und
  // veröffentlicht keinen Planwert als beobachteten Istzustand.
  [[nodiscard]] virtual PlanResult on_plan(MotionPlan plan) = 0;
};
} // namespace sim::entities
#endif
