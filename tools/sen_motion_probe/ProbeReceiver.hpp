#ifndef SIM_SEN_PROBE_RECEIVER_HPP
#define SIM_SEN_PROBE_RECEIVER_HPP
#include <algorithm>
#include <map>
#include <memory>
#include <sim/application/MotionApplication.hpp>
#include <sim/application/MotionWorkspace.hpp>
#include <sim/entities/MotionFeed.hpp>
#include <stdexcept>
#include <string>
#include <thread>
#include <utility>
#include <vector>

namespace sim::sen_demo::probe
{
inline constexpr auto* PRIMARY_SOURCE = "sen-demo-primary";
inline constexpr auto* SECONDARY_SOURCE = "sen-demo-secondary";

inline void require(bool condition, const std::string& message)
{
  if (!condition)
  {
    throw std::runtime_error(message);
  }
}

struct ViewSink final : presentation::IMotionWorkspaceSink
{
  void on_motion_workspace_view(presentation::MotionWorkspaceView /*view*/) noexcept override {}
};

// Testempfänger mit eigenen Werten: lässt sich auch ohne Qt und SEN prüfen.
// Die Zuordnung ist eine ausdrückliche Fixture-Konfiguration, keine allgemeine
// Produktkorrelation anhand von Flugzeugnamen oder SEN-Objektkennungen.
class ProbeReceiver final
{
public:
  explicit ProbeReceiver(bool multibus = false)
    : workspace_(std::make_shared<application::MotionWorkspace>("sen-demo", std::make_shared<ViewSink>()))
    , application_("sen-demo", workspace_)
    , multibus_(multibus)
  {
    for (auto& expected : expectations(multibus))
    {
      application_.register_entity(expected.entity, "Integration " + expected.entity.value);
      entities::MotionPlan plan{{"sen-demo", expected.entity}, {"demo-planning", expected.entity.value, 1}, {}};
      plan.motion.altitude_msl_m = expected.plan_height;
      require(workspace_->on_plan(plan) == entities::PlanResult::Accepted, "Testplanung wurde abgewiesen.");
      const auto source = expected.source.value;
      contexts_.emplace(source, Context{std::move(expected)});
    }
  }

  void accept(entities::MotionFeedEvent event)
  {
    require(owner_ == std::this_thread::get_id(), "Fachdaten müssen im Anwendungsthread verarbeitet werden.");
    std::visit(
      [this](auto&& value) {
        consume(std::forward<decltype(value)>(value));
      },
      std::move(event));
  }

  [[nodiscard]] bool finished() const
  {
    // Ein Quellenverlust beendet nicht den Empfang von anderen Bussen.
    return std::all_of(contexts_.begin(), contexts_.end(), [](const auto& pair) {
      return pair.second.lost;
    });
  }

  void verify() const
  {
    require(finished(), "Es fehlen Quellenverlustmeldungen.");
    require(workspace_->snapshot().size() == contexts_.size(), "Eigene Entitäten wurden vermischt oder gelöscht.");
    for (const auto& pair : contexts_)
    {
      verify_context(pair.second);
    }
    require(!multibus_ || secondary_continued_, "Der zweite Bus hat nach dem ersten Quellenverlust nichts geliefert.");
  }

private:
  struct Expectation
  {
    types::SourceId source;
    types::EntityId entity;
    double initial_height;
    double changed_height;
    double plan_height;
    entities::MotionState final_values;
  };

  struct Context
  {
    Expectation expected;
    unsigned discovered{}, removed{};
    bool ready{}, lost{}, initial_seen{}, changed_seen{};
  };

  static std::vector<Expectation> expectations(bool multibus)
  {
    Expectation primary{{multibus ? PRIMARY_SOURCE : "sen-demo-source"}, {"demo-entity"}, 1500, 1600, 1200, {}};
    primary.final_values.altitude_msl_m = 1800;
    primary.final_values.course_over_ground_deg = 95;
    primary.final_values.ground_speed_mps = 210;
    std::vector<Expectation> result{std::move(primary)};
    if (multibus)
    {
      Expectation secondary{{SECONDARY_SOURCE}, {"secondary-entity"}, 2500, 2600, 2200, {}};
      secondary.final_values.altitude_msl_m = 2800;
      secondary.final_values.course_over_ground_deg = 195;
      secondary.final_values.ground_speed_mps = 110;
      result.push_back(std::move(secondary));
    }
    return result;
  }

  Context& context(const types::SourceId& source)
  {
    const auto found = contexts_.find(source.value);
    if (found == contexts_.end())
    {
      throw std::runtime_error("Unbekannte Testquelle: " + source.value);
    }
    return found->second;
  }

  Context& live_context(const types::SourceId& source)
  {
    auto& current = context(source);
    require(current.ready && !current.lost, "Nachricht außerhalb der Quellenlebensdauer: " + source.value);
    return current;
  }

  [[nodiscard]] presentation::MotionWorkspaceView view_for(const types::EntityId& entity) const
  {
    const auto views = workspace_->snapshot();
    const auto found = std::find_if(views.begin(), views.end(), [&](const auto& view) {
      return view.observed.entity.value == entity.value;
    });
    if (found == views.end())
    {
      throw std::runtime_error("Erwartete Testentität fehlt: " + entity.value);
    }
    return *found; // Eigener Lesestand, keine Referenz auf eine temporäre Liste.
  }

  void consume(const entities::MotionSourceReady& value)
  {
    auto& current = context(value.source);
    require(!current.ready && value.epoch == 1, "Unerwarteter Start des Testquellenkontexts.");
    application_.begin_source(value.source, value.epoch);
    current.ready = true;
  }

  void consume(const entities::MotionObjectDiscovered& value)
  {
    auto& current = live_context(value.key.source);
    application_.bind_object(value.key, current.expected.entity, 100);
    ++current.discovered;
  }

  void consume(entities::MotionObservation value)
  {
    auto& current = live_context(value.source_object.source);
    const auto height = value.motion.altitude_msl_m;
    require(application_.on_motion(std::move(value)) == entities::ObservationResult::Accepted,
            "Beobachtung abgewiesen: " + current.expected.source.value);
    current.initial_seen = current.initial_seen || height == current.expected.initial_height;
    current.changed_seen = current.changed_seen || height == current.expected.changed_height;
    if (multibus_ && current.expected.source.value == SECONDARY_SOURCE && context({PRIMARY_SOURCE}).lost)
    {
      secondary_continued_ = true;
    }
  }

  void consume(const entities::MotionObjectRemoved& value)
  {
    auto& current = live_context(value.key.source);
    application_.remove_object(value.key);
    ++current.removed;
  }

  void consume(const entities::MotionSourceLost& value)
  {
    auto& current = live_context(value.source);
    require(value.epoch == 1, "Unerwartete Epoch beim Quellenverlust.");
    application_.disconnect_source(value.source, value.epoch);
    current.lost = true;
    if (multibus_ && value.source.value == PRIMARY_SOURCE)
    {
      const auto first = view_for(current.expected.entity);
      const auto second = view_for(context({SECONDARY_SOURCE}).expected.entity);
      require(first.observed.altitude_msl_m.state == presentation::ValueState::Stale,
              "Erster Quellenverlust muss den ersten Lesestand als veraltet erhalten.");
      require(second.observed.altitude_msl_m.state == presentation::ValueState::Available,
              "Erster Quellenverlust darf den zweiten Bus nicht abmelden.");
    }
  }

  void verify_context(const Context& current) const
  {
    const auto prefix = current.expected.source.value + ": ";
    require(current.discovered == 2, prefix + "Discovery: erwartet 2, empfangen " + std::to_string(current.discovered));
    require(current.removed == 1,
            prefix + "Objektentfernung: erwartet 1, empfangen " + std::to_string(current.removed));
    require(current.initial_seen, prefix + "Erstbeobachtung fehlt.");
    require(current.changed_seen, prefix + "Änderungsbenachrichtigung fehlt.");
    const auto view = view_for(current.expected.entity);
    const auto& expected = current.expected.final_values;
    require(view.observed.altitude_msl_m.value == expected.altitude_msl_m, prefix + "Letzte Höhe fehlt.");
    require(view.observed.course_over_ground_deg.value == expected.course_over_ground_deg,
            prefix + "Letzter Kurs fehlt.");
    require(view.observed.ground_speed_mps.value == expected.ground_speed_mps,
            prefix + "Letzte Geschwindigkeit fehlt.");
    require(view.observed.altitude_msl_m.state == presentation::ValueState::Stale &&
              view.observed.course_over_ground_deg.state == presentation::ValueState::Stale &&
              view.observed.ground_speed_mps.state == presentation::ValueState::Stale,
            prefix + "Nach Quellenverlust müssen die Beobachtungen als veraltet erhalten bleiben.");
    if (!view.plan)
    {
      throw std::runtime_error(prefix + "Die getrennte Planung fehlt.");
    }
    require(view.plan->motion.altitude_msl_m == current.expected.plan_height, prefix + "Planung wurde verändert.");
  }

  std::thread::id owner_ = std::this_thread::get_id();
  std::shared_ptr<application::MotionWorkspace> workspace_;
  application::MotionApplication application_;
  std::map<std::string, Context> contexts_;
  bool multibus_{};
  bool secondary_continued_{};
};
} // namespace sim::sen_demo::probe
#endif
