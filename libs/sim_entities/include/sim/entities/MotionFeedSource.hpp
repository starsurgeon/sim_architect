#ifndef SIM_ENTITIES_MOTION_FEED_SOURCE_HPP
#define SIM_ENTITIES_MOTION_FEED_SOURCE_HPP
#include <memory>
#include <sim/entities/MotionFeed.hpp>

// Die optionale C++-Sessionfähigkeit wird per RTTI über eine Modulgrenze geprüft.
// Ihre Typinformation muss auch bei sonst versteckten Plugin-Symbolen sichtbar
// sein. Qt lädt weiterhin die Factory; dies ist kein weiterer Pluginlader.
#if defined(__GNUC__) && !defined(_WIN32)
#define SIM_MOTION_FEED_INTERFACE __attribute__((visibility("default")))
#else
#define SIM_MOTION_FEED_INTERFACE
#endif

namespace sim::entities
{
class SIM_MOTION_FEED_INTERFACE IMotionFeedSource
{
public:
  IMotionFeedSource() = default;
  virtual ~IMotionFeedSource() = default;
  IMotionFeedSource(const IMotionFeedSource&) = delete;
  IMotionFeedSource& operator=(const IMotionFeedSource&) = delete;
  IMotionFeedSource(IMotionFeedSource&&) = delete;
  IMotionFeedSource& operator=(IMotionFeedSource&&) = delete;
  // Einmalig im Session-Ausführungsthread, nach create() und vor start().
  // Der Sink ist threadfähig. stop() der Session muss auch alle Schreiber
  // dieses Ports beenden; seine Rückkehr ist die Voraussetzung für den Drain.
  virtual void bind_motion_sink(std::shared_ptr<IMotionFeedSink> sink) = 0;
};
} // namespace sim::entities

#undef SIM_MOTION_FEED_INTERFACE
#endif
