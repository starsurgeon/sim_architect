#include "ScenarioProducer.hpp"

#include <chrono>
#include <demo_motion.stl.h>
#include <sen/core/obj/object_source.h>
#include <sen/kernel/component.h>
#include <sen/kernel/component_api.h>
#include <stdexcept>
#include <utility>

namespace sim::sen_demo::test
{
namespace
{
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

class ScenarioProducer final : public sen::kernel::Component
{
public:
  ScenarioProducer(std::string bus, ScenarioVariation variation)
    : bus_(std::move(bus))
    , variation_(variation)
  {}

  ~ScenarioProducer() override = default;
  ScenarioProducer(const ScenarioProducer&) = delete;
  ScenarioProducer& operator=(const ScenarioProducer&) = delete;
  ScenarioProducer(ScenarioProducer&&) = delete;
  ScenarioProducer& operator=(ScenarioProducer&&) = delete;

  // NOLINTNEXTLINE(cppcoreguidelines-rvalue-reference-param-not-moved)
  sen::kernel::PassResult init(sen::kernel::InitApi&& api) override
  {
    source_ = api.getSource(bus_);
    return sen::kernel::done();
  }

  sen::kernel::FuncResult run(sen::kernel::RunApi& api) override
  {
    return api.execLoop(std::chrono::milliseconds(20), [this] {
      stimulate();
    });
  }

  // NOLINTNEXTLINE(cppcoreguidelines-rvalue-reference-param-not-moved)
  sen::kernel::FuncResult unload(sen::kernel::UnloadApi&& /*api*/) override
  {
    aircraft_.reset();
    source_.reset();
    return sen::Ok();
  }

private:
  struct Sample
  {
    double altitude_msl_m;
    double course_over_ground_deg;
    double ground_speed_mps;
  };

  void set_values(Sample values)
  {
    aircraft_->setNextAltitudeMslM(values.altitude_msl_m + variation_.altitude_offset_m);
    aircraft_->setNextCourseOverGroundDeg(values.course_over_ground_deg + variation_.course_offset_deg);
    aircraft_->setNextGroundSpeedMps(values.ground_speed_mps + variation_.speed_offset_mps);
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
    // Nur diese Testkomponente schreibt in SEN. Der Reader erfährt davon über
    // einen eigenen Bus-Teilnehmer; er ruft diese Funktionen niemals auf.
    const auto cycle = cycle_++;
    if (cycle < variation_.start_cycle)
    {
      return;
    }
    switch (cycle - variation_.start_cycle)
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

  std::string bus_;
  ScenarioVariation variation_;
  std::shared_ptr<sen::ObjectSource> source_;
  std::shared_ptr<Aircraft> aircraft_;
  unsigned cycle_{};
};
} // namespace

std::unique_ptr<sen::kernel::Component> make_scenario_producer(std::string bus, ScenarioVariation variation)
{
  return std::make_unique<ScenarioProducer>(std::move(bus), variation);
}
} // namespace sim::sen_demo::test
