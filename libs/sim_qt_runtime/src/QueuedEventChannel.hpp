#ifndef SIM_QT_RUNTIME_QUEUED_EVENT_CHANNEL_HPP
#define SIM_QT_RUNTIME_QUEUED_EVENT_CHANNEL_HPP
#include "TypedQueuedEventChannel.hpp"

#include <sim/source/Backend.hpp>

namespace sim::qt_runtime::detail
{
// Bestehender Status-/Diagnosekanal, jetzt über dieselbe typisierte Mechanik.
using QueuedEventChannel = TypedQueuedEventChannel<source::BackendEvent, source::IBackendEventSink>;
} // namespace sim::qt_runtime::detail
#endif
