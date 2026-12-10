#include <sim/sen_demo/Fixture.hpp>

// Fremde und erzeugte Typen sind ausschließlich in dieser Implementierung.
#include <atomic>
#include <chrono>
#include <demo_motion.stl.h>
#include <map>
#include <sen/core/meta/type_registry.h>
#include <sen/core/obj/object_source.h>
#include <sen/core/obj/subscription.h>
#include <sen/kernel/test_kernel.h>
#include <stdexcept>
#include <utility>
#include <vector>

namespace sim::sen_demo
{
namespace
{
constexpr auto* BUS = "local.sim_demo";
constexpr auto* RUN = "sen-demo";

class Aircraft final : public sim_demo::AircraftBase
{
public:
  using AircraftBase::AircraftBase;
  ~Aircraft() override = default;
  Aircraft(const Aircraft&) = delete;
  Aircraft& operator=(const Aircraft&) = delete;
  Aircraft(Aircraft&&) = delete;
  Aircraft& operator=(Aircraft&&) = delete;
};

class MotionComponent final : public sen::kernel::Component
{
public:
  MotionComponent(std::shared_ptr<entities::IMotionFeedSink> sink, std::atomic_bool& rejected)
    : sink_(std::move(sink))
    , rejected_(rejected)
  {}

  ~MotionComponent() override = default;
  MotionComponent(const MotionComponent&) = delete;
  MotionComponent& operator=(const MotionComponent&) = delete;
  MotionComponent(MotionComponent&&) = delete;
  MotionComponent& operator=(MotionComponent&&) = delete;

  // Die nicht verschiebbare SEN-API schreibt diese Override-Signatur vor.
  // NOLINTNEXTLINE(cppcoreguidelines-rvalue-reference-param-not-moved)
  sen::kernel::PassResult init(sen::kernel::InitApi&& api) override
  {
    api.getTypes().add(sim_demo::AircraftInterface::meta());
    source_ = api.getSource(BUS);
    send(entities::MotionSourceReady{{"sen-demo-source"}, 1});
    // Abonnieren vor dem Erzeugen: wir prüfen echte Discovery-Callbacks,
    // nicht eine von der Testquelle direkt ausgefüllte Objektliste.
    subscription_ = api.selectAllFrom<sim_demo::AircraftInterface>(
      BUS,
      [this, queue = api.getWorkQueue()](const auto& added) {
        for (auto* object : added)
        {
          const auto id = object->asObject().getId();
          const types::SourceObjectKey key{{"sen-demo-source"}, 1, std::to_string(id.get()), ++generations_[id]};
          auto& entry = entries_.try_emplace(id, Entry{object, key, {}, true}).first->second;
          send(entities::MotionObjectDiscovered{key, object->asObject().getName()});
          // Mehrere Property-Änderungen desselben SEN-Zyklus führen am Ende
          // des Zyklus zu genau einem vollständigen eigenen Lesestand.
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
      stimulate();
      publish_dirty();
    });
  }

  // Auch unload folgt dem festen SEN-Lebenszyklusvertrag.
  // NOLINTNEXTLINE(cppcoreguidelines-rvalue-reference-param-not-moved)
  sen::kernel::FuncResult unload(sen::kernel::UnloadApi&& /*api*/) override
  {
    // SEN meldet beim normalen Subscription-Abbau auch alle verbleibenden
    // Objekte als entfernt. Hier endet jedoch die Quelle, nicht das Flugzeug.
    // Ohne diese Trennung würde der Datenkern den letzten Lesestand löschen,
    // bevor MotionSourceLost ihn als veraltet markieren kann.
    if (subscription_)
    {
      subscription_->release(false);
    }
    subscription_.reset();
    entries_.clear();
    aircraft_.reset();
    source_.reset();
    return sen::Ok();
  }

private:
  struct Entry
  {
    sim_demo::AircraftInterface* object; // Nur innerhalb des SEN-Kontexts gültig.
    types::SourceObjectKey key;
    std::vector<sen::ConnectionGuard> guards;
    bool dirty;
  };

  struct Sample
  {
    double altitude_msl_m;
    double course_over_ground_deg;
    double ground_speed_mps;
  };

  void set_values(Sample values)
  {
    aircraft_->setNextAltitudeMslM(values.altitude_msl_m);
    aircraft_->setNextCourseOverGroundDeg(values.course_over_ground_deg);
    aircraft_->setNextGroundSpeedMps(values.ground_speed_mps);
  }

  void add_aircraft(const std::string& name, Sample values)
  {
    aircraft_ = std::make_shared<Aircraft>(name, sen::VarMap{});
    set_values(values);
    if (!source_->add(aircraft_))
    {
      throw std::runtime_error("SEN-Testobjekt konnte nicht veröffentlicht werden.");
    }
  }

  void stimulate()
  {
    // Ausschließlich Teststimulation im SEN-Kontext. setNext schreibt den
    // nächsten Zustand; commit/drain und Benachrichtigung erledigt SEN.
    switch (cycle_++)
    {
    case 0:
      add_aircraft("first", {1500, 90, 200});
      break;
    case 1:
      set_values({1600, 95, 210});
      break;
    case 3:
      source_->remove(aircraft_);
      aircraft_.reset();
      break;
    case 4:
      add_aircraft("second", {1700, 90, 200});
      break;
    case 5:
      set_values({1800, 95, 210});
      break;
    default:
      break;
    }
  }

  void publish_dirty()
  {
    for (auto& pair : entries_)
    {
      auto& entry = pair.second;
      if (entry.dirty)
      {
        entry.dirty = false;
        // Virtuelle Testzeit beginnt bei null. Der Zeitstempel stammt vom
        // SEN-Commit, nicht vom späteren Zustellzeitpunkt im Qt-Thread.
        const auto ms = entry.object->asObject().getLastCommitTime().sinceEpoch().getNanoseconds() / 1000000;
        entities::MotionObservation observation{entry.key, ++sequence_, {RUN, ms}, {}};
        observation.motion.altitude_msl_m = entry.object->getAltitudeMslM();
        observation.motion.course_over_ground_deg = entry.object->getCourseOverGroundDeg();
        observation.motion.ground_speed_mps = entry.object->getGroundSpeedMps();
        send(std::move(observation));
      }
    }
  }

  void send(entities::MotionFeedEvent event)
  {
    if (!rejected_.load() && !sink_->publish(std::move(event)))
    {
      rejected_.store(true); // Nach Ablehnung keine weiteren Daten liefern.
    }
  }

  std::shared_ptr<entities::IMotionFeedSink> sink_;
  std::atomic_bool& rejected_;
  std::shared_ptr<sen::ObjectSource> source_;
  std::shared_ptr<sen::Subscription<sim_demo::AircraftInterface>> subscription_;
  std::shared_ptr<Aircraft> aircraft_;
  std::map<sen::ObjectId, Entry> entries_;
  std::map<sen::ObjectId, std::uint64_t> generations_;
  std::uint64_t sequence_{};
  unsigned cycle_{};
};
} // namespace

void run_motion_fixture(const std::shared_ptr<entities::IMotionFeedSink>& sink)
{
  if (!sink)
  {
    throw std::invalid_argument("SEN-Fixture braucht einen eigenen Übergabeport.");
  }
  std::atomic_bool rejected{false};
  MotionComponent component(sink, rejected);
  {
    sen::kernel::TestKernel kernel(&component);
    kernel.step(12); // Deterministische SEN-Zyklen; kein Anwendungs-poll().
  } // Kernel und SEN-Threads vollständig beenden, bevor lokale Daten verfallen.
  if (rejected.load() || !sink->publish(entities::MotionSourceLost{{"sen-demo-source"}, 1}))
  {
    throw std::runtime_error("Empfänger hat SEN-Testdaten abgewiesen.");
  }
}
} // namespace sim::sen_demo
