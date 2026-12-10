#include "MotionReader.hpp"

// SEN und das generierte Testprotokoll bleiben hinter der Adaptergrenze.
#include <chrono>
#include <demo_motion.stl.h>
#include <map>
#include <sen/core/meta/type_registry.h>
#include <sen/core/obj/subscription.h>
#include <sen/kernel/component.h>
#include <sen/kernel/component_api.h>
#include <stdexcept>
#include <utility>
#include <vector>

namespace sim::sen_demo::detail
{
namespace
{
class MotionReader final : public sen::kernel::Component
{
public:
  MotionReader(ReaderConfig config,
               std::shared_ptr<entities::IMotionFeedSink> sink,
               std::atomic_bool& rejected,
               ReaderControl& control)
    : config_(std::move(config))
    , sink_(std::move(sink))
    , rejected_(rejected)
    , control_(control)
  {
    if (config_.bus.empty() || config_.source.value.empty() || config_.epoch == 0 || config_.run.empty() || !sink_)
    {
      throw std::invalid_argument("SEN-Leseadapter braucht Bus, Quellenkontext, Lauf und Empfänger.");
    }
  }

  ~MotionReader() override = default;
  MotionReader(const MotionReader&) = delete;
  MotionReader& operator=(const MotionReader&) = delete;
  MotionReader(MotionReader&&) = delete;
  MotionReader& operator=(MotionReader&&) = delete;

  // Die nicht verschiebbare SEN-API schreibt diese Override-Signatur vor.
  // NOLINTNEXTLINE(cppcoreguidelines-rvalue-reference-param-not-moved)
  sen::kernel::PassResult init(sen::kernel::InitApi&& api) override
  {
    api.getTypes().add(sim_demo::AircraftInterface::meta());
    send(entities::MotionSourceReady{config_.source, config_.epoch});
    // Diese Komponente erzeugt keine Flugzeuge. Sie entdeckt die Objekte
    // einer anderen SEN-Komponente ausschließlich über den konfigurierten Bus.
    subscription_ = api.selectAllFrom<sim_demo::AircraftInterface>(
      config_.bus,
      [this, queue = api.getWorkQueue()](const auto& added) {
        for (auto* object : added)
        {
          const auto id = object->asObject().getId();
          const types::SourceObjectKey key{config_.source, config_.epoch, std::to_string(id.get()), ++generations_[id]};
          auto& entry = entries_.try_emplace(id, Entry{object, key, {}, true}).first->second;
          send(entities::MotionObjectDiscovered{key, object->asObject().getName()});
          // Mehrere Property-Änderungen werden im SEN-Kontext zusammengefasst.
          // Kein Callback reicht einen geliehenen Objektzeiger an Qt weiter.
          auto changed = [this, id] {
            const auto found = entries_.find(id);
            if (found != entries_.end())
            {
              found->second.dirty = true;
            }
          };
          entry.guards.push_back(object->onAltitudeMslMChanged({queue, changed}));
          entry.guards.push_back(object->onCourseOverGroundDegChanged({queue, changed}));
          entry.guards.push_back(object->onGroundSpeedMpsChanged({queue, changed}));
        }
      },
      [this](const auto& removed) {
        for (auto* object : removed)
        {
          const auto id = object->asObject().getId();
          const auto found = entries_.find(id);
          if (found != entries_.end())
          {
            send(entities::MotionObjectRemoved{found->second.key});
            entries_.erase(found); // Guards vor dem Ende der Objektbindung lösen.
          }
        }
      });
    return sen::kernel::done();
  }

  sen::kernel::FuncResult run(sen::kernel::RunApi& api) override
  {
    return api.execLoop(std::chrono::milliseconds(20), [this] {
      if (control_.stop_requested.load())
      {
        stop_reading();
      }
      else if (!control_.stopped.load())
      {
        publish_dirty();
      }
    });
  }

  // NOLINTNEXTLINE(cppcoreguidelines-rvalue-reference-param-not-moved)
  sen::kernel::FuncResult unload(sen::kernel::UnloadApi&& /*api*/) override
  {
    detach();
    return sen::Ok();
  }

private:
  void detach()
  {
    // Abmelden ist kein fachliches Entfernen der noch vorhandenen Flugzeuge.
    if (subscription_)
    {
      subscription_->release(false);
    }
    subscription_.reset();
    entries_.clear();
  }

  void stop_reading()
  {
    if (!control_.stopped.load())
    {
      // Ausschließlich der SEN-Kontext löst Subscription und Guards. Andere
      // Busse laufen weiter. Nach Quellenverlust kommt von diesem Reader nichts.
      detach();
      send(entities::MotionSourceLost{config_.source, config_.epoch});
      control_.stopped.store(true);
    }
  }

  struct Entry
  {
    const sim_demo::AircraftInterface* object; // Ausschließlich lesender Zugriff im SEN-Kontext.
    types::SourceObjectKey key;
    std::vector<sen::ConnectionGuard> guards;
    bool dirty;
  };

  void publish_dirty()
  {
    for (auto& pair : entries_)
    {
      auto& entry = pair.second;
      if (entry.dirty)
      {
        entry.dirty = false;
        // Der Zeitstempel stammt vom SEN-Commit, nicht von der Qt-Zustellung.
        const auto ms = entry.object->asObject().getLastCommitTime().sinceEpoch().getNanoseconds() / 1000000;
        entities::MotionObservation observation{entry.key, ++sequence_, {config_.run, ms}, {}};
        observation.motion.altitude_msl_m = entry.object->getAltitudeMslM();
        observation.motion.course_over_ground_deg = entry.object->getCourseOverGroundDeg();
        observation.motion.ground_speed_mps = entry.object->getGroundSpeedMps();
        send(std::move(observation));
      }
    }
  }

  void send(entities::MotionFeedEvent event)
  {
    if (!control_.stopped.load() && !rejected_.load() && !sink_->publish(std::move(event)))
    {
      rejected_.store(true); // Nach Ablehnung keine weiteren Daten liefern.
    }
  }

  ReaderConfig config_;
  std::shared_ptr<entities::IMotionFeedSink> sink_;
  std::atomic_bool& rejected_;
  ReaderControl& control_;
  std::shared_ptr<sen::Subscription<sim_demo::AircraftInterface>> subscription_;
  std::map<sen::ObjectId, Entry> entries_;
  std::map<sen::ObjectId, std::uint64_t> generations_;
  std::uint64_t sequence_{};
};
} // namespace

std::unique_ptr<sen::kernel::Component> make_motion_reader(ReaderConfig config,
                                                           std::shared_ptr<entities::IMotionFeedSink> sink,
                                                           std::atomic_bool& rejected,
                                                           ReaderControl& control)
{
  return std::make_unique<MotionReader>(std::move(config), std::move(sink), rejected, control);
}
} // namespace sim::sen_demo::detail
