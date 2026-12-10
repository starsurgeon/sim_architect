#ifndef SIM_QT_RUNTIME_QUEUED_EVENT_CHANNEL_HPP
#define SIM_QT_RUNTIME_QUEUED_EVENT_CHANNEL_HPP
#include <sim/qt_support/detail/TypedQueuedEventChannel.hpp>
#include <sim/source/Backend.hpp>

namespace sim::qt_runtime::detail
{
// Bestehender Status-/Diagnosekanal, jetzt über dieselbe typisierte Mechanik.
using QueuedEventChannel = qt_support::detail::TypedQueuedEventChannel<source::BackendEvent, source::IBackendEventSink>;
} // namespace sim::qt_runtime::detail
#endif
