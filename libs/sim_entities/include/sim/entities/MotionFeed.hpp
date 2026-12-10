#ifndef SIM_ENTITIES_MOTION_FEED_HPP
#define SIM_ENTITIES_MOTION_FEED_HPP
#include <sim/entities/Motion.hpp>
#include <string>
#include <variant>
#include <vector>

namespace sim::entities
{
// Die Lebensdauer eines technischen Quellenobjekts ist keine Aussage über
// Existenz oder Löschung der zugeordneten fachlichen Entität.
struct MotionSourceReady
{
  types::SourceId source;
  types::SourceEpoch epoch{};
};

struct MotionObjectDiscovered
{
  types::SourceObjectKey key;
  std::string label;
};

struct MotionObjectRemoved
{
  types::SourceObjectKey key;
};

struct MotionSourceLost
{
  types::SourceId source;
  types::SourceEpoch epoch{};
};

using MotionFeedEvent =
  std::variant<MotionSourceReady, MotionObjectDiscovered, MotionObservation, MotionObjectRemoved, MotionSourceLost>;
using MotionFeedBatch = std::vector<MotionFeedEvent>;

class IMotionFeedSink
{
public:
  IMotionFeedSink() = default;
  virtual ~IMotionFeedSink() = default;
  IMotionFeedSink(const IMotionFeedSink&) = delete;
  IMotionFeedSink& operator=(const IMotionFeedSink&) = delete;
  IMotionFeedSink(IMotionFeedSink&&) = delete;
  IMotionFeedSink& operator=(IMotionFeedSink&&) = delete;
  // Threadübergreifender Übergabeport; übernimmt eigene Werte. Der Empfänger
  // ordnet Lebensdauer und Beobachtung gemeinsam im Anwendungsthread.
  // false bedeutet abgewiesen; der Adapter muss dann seine Lieferung beenden.
  // Mehrere Lieferanten einer Quelle ordnen Sequenzvergabe und publish gemeinsam.
  virtual bool publish(MotionFeedEvent event) noexcept = 0;
};
} // namespace sim::entities
#endif
