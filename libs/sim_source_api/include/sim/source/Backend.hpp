#ifndef SIM_SOURCE_BACKEND_HPP
#define SIM_SOURCE_BACKEND_HPP
#include <cstdint>
#include <map>
#include <memory>
#include <sim/types/Source.hpp>
#include <stdexcept>
#include <string>
#include <variant>
#include <vector>

namespace sim::source
{
enum class SourceState : std::uint8_t
{
  Created,
  Starting,
  Ready,
  Stopped,
  Failed,
};
enum class Severity : std::uint8_t
{
  Info,
  Warning,
  Error,
};

struct SourceStatus
{
  types::SourceId source;
  types::SourceEpoch epoch{};
  types::SourceSequence sequence{};
  SourceState state{SourceState::Created};
  std::string detail;
};

struct Diagnostic
{
  types::SourceId source;
  types::SourceEpoch epoch{};
  types::SourceSequence sequence{};
  Severity severity{Severity::Info};
  std::string code, detail;
};

struct BackendDescriptor
{
  std::string plugin_id, backend_kind;
};

struct BackendConfig
{
  types::SourceId source;
  // Nur Adapterkonfiguration. Fachliche Daten bekommen eigene typisierte Ports.
  std::map<std::string, std::string> options;
};

using BackendEvent = std::variant<SourceStatus, Diagnostic>;
using EventBatch = std::vector<BackendEvent>;

class BackendError : public std::runtime_error
{
public:
  using std::runtime_error::runtime_error;
};

class IBackendEventSink
{
public:
  IBackendEventSink() = default;
  virtual ~IBackendEventSink() = default;
  IBackendEventSink(const IBackendEventSink&) = delete;
  IBackendEventSink& operator=(const IBackendEventSink&) = delete;
  IBackendEventSink(IBackendEventSink&&) = delete;
  IBackendEventSink& operator=(IBackendEventSink&&) = delete;
  // Darf aus Datenquellen-Threads aufgerufen werden. Der Wert besitzt seine Daten;
  // SEN-Referenzen und geliehene Zeiger dürfen diese Grenze nicht überqueren.
  // Datenlieferanten einer Quelle müssen Sequenzvergabe und publish gemeinsam ordnen.
  // false bedeutet: geschlossen oder überlastet. Es gibt kein stilles Verwerfen.
  virtual bool publish(BackendEvent event) noexcept = 0;
};

class IBackendSession
{
public:
  IBackendSession() = default;
  virtual ~IBackendSession() = default;
  IBackendSession(const IBackendSession&) = delete;
  IBackendSession& operator=(const IBackendSession&) = delete;
  IBackendSession(IBackendSession&&) = delete;
  IBackendSession& operator=(IBackendSession&&) = delete;
  // create/start/stop/Zerstörung gehören in denselben Session-Ausführungsthread.
  // publish() meldet Datenverfügbarkeit; der Anwender benötigt kein poll().
  virtual void start(std::shared_ptr<IBackendEventSink> sink) = 0;
  // Stoppt alle Datenquellen-Threads und wartet auf deren Ende, bevor der Aufruf zurückkehrt. Darf
  // nicht auf den GUI-Thread warten. Auch vor start(), nach Startfehlern und
  // wiederholt zulässig: optionale Portverdrahtung kann vor dem Start scheitern.
  virtual void stop() noexcept = 0;
};

class IBackendFactory
{
public:
  IBackendFactory() = default;
  virtual ~IBackendFactory() = default;
  IBackendFactory(const IBackendFactory&) = delete;
  IBackendFactory& operator=(const IBackendFactory&) = delete;
  IBackendFactory(IBackendFactory&&) = delete;
  IBackendFactory& operator=(IBackendFactory&&) = delete;
  // Factories sind zustandslos/reentrant. create() läuft im Session-Ausführungsthread,
  // auch wenn ein technisches Qt-Plugin-Objekt im Loader-Thread lebt.
  [[nodiscard]] virtual BackendDescriptor descriptor() const = 0;
  [[nodiscard]] virtual std::unique_ptr<IBackendSession> create(const BackendConfig& config) const = 0;
};
} // namespace sim::source
#endif
