// Erzeugt aus dem eigenen Schema. Änderungen in schemas/ pflegen.
#ifndef SIM_GENERATED_MOTIONSTORE_HPP
#define SIM_GENERATED_MOTIONSTORE_HPP
#include <sim/entities/MotionRules.hpp>
#include <sim/state/ContributionStore.hpp>

namespace sim::state
{
using MotionContribution = Contribution<entities::MotionObservation>;
using MotionStore = ContributionStore<entities::MotionObservation, entities::MotionRules>;

} // namespace sim::state
#endif
