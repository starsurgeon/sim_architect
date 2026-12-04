#ifndef SIM_TYPES_SOURCE_HPP
#define SIM_TYPES_SOURCE_HPP
#include <cstdint>
#include <string>

namespace sim::types
{
// Diese ID gehört unserer Anwendung. Sie ist weder eine SEN-Busadresse noch
// eine generierte FOM-ID. So bleibt der Vertrag auch für andere Backends nutzbar.
// Die Composition Root vergibt SourceIds eindeutig für gleichzeitig aktive Sessions.
struct SourceId
{
  std::string value;
};

// Epoch 0 bedeutet: noch kein Backend-Status empfangen. Ein Backend meldet
// positive, monoton steigende Epochs; die Sequenz beginnt darin jeweils neu.
using SourceEpoch = std::uint64_t;
using SourceSequence = std::uint64_t;
} // namespace sim::types

#endif // SIM_TYPES_SOURCE_HPP
