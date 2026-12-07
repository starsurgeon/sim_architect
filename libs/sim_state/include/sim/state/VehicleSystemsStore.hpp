// Erzeugt aus dem eigenen Schema. Änderungen in schemas/ pflegen.
#ifndef SIM_GENERATED_VEHICLESYSTEMSSTORE_HPP
#define SIM_GENERATED_VEHICLESYSTEMSSTORE_HPP
#include <sim/entities/VehicleSystemsRules.hpp>
#include <sim/state/ContributionStore.hpp>

namespace sim::state
{
using VehicleSystemsContribution = Contribution<entities::VehicleSystemsObservation>;
using VehicleSystemsStore = ContributionStore<entities::VehicleSystemsObservation, entities::VehicleSystemsRules>;

} // namespace sim::state
#endif
