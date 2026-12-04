#ifndef SIM_SOURCE_BACKEND_HPP
#define SIM_SOURCE_BACKEND_HPP
#include <cstddef>
#include <cstdint>
#include <map>
#include <sim/types/Source.hpp>
#include <stdexcept>
#include <string>

namespace sim::source
{
// Fachliche Beobachtungen (Entitäten, Wetter, Funksprüche) bekommen später ihre
// eigenen Modul-Ports. Dieses gemeinsame API enthält nur den Quellenlebenszyklus.
enum class SourceState : std::uint8_t
{
  Created,
  Starting,
  Ready,
  Stopped,
  Failed
};
enum class Severity : std::uint8_t
{
  Info,
  Warning,
  Error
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
  // Optionen werden nur vom ausgewählten Backend interpretiert. Das ist
  // Konfiguration, kein generischer Datenkanal für FOM-/Fachdaten.
  std::map<std::string, std::string> options;
};

class BackendError : public std::runtime_error
{
public:
  using std::runtime_error::runtime_error;
};

class IBackendObserver
{
public:
  virtual ~IBackendObserver() = default;
  // Referenzen sind nur während des Aufrufs gültig. Wer einen Wert behalten
  // möchte, kopiert ihn in seine eigene Queue oder seinen eigenen Zustand.
  virtual void on_status(const SourceStatus&) = 0;
  virtual void on_diagnostic(const Diagnostic&) = 0;
};

class IBackendSession
{
public:
  virtual ~IBackendSession() = default;
  virtual BackendDescriptor descriptor() const = 0;
  virtual void start(IBackendObserver&) = 0;
  // Der aufrufende Owner-Thread erhält hier höchstens max_events Rückrufe.
  // poll() wartet nicht auf neue Daten. Ein späterer SEN-Adapter betreibt seine
  // Runner intern und übergibt hier nur bereits kopierte Nachrichten.
  virtual std::size_t poll(std::size_t max_events = 64) = 0;
  // stop() ist idempotent. Danach werden keine Observer-Rückrufe mehr erzeugt.
  // status() liefert anschließend den terminalen Stand auch ohne weiteren poll().
  virtual void stop() = 0;
  virtual SourceStatus status() const = 0;
};

// Alle Operationen einschließlich Zerstörung erfolgen im Erzeuger-Thread.
// Der Observer lebt mindestens bis zum Ende von stop(). start/poll/stop dürfen aus einem
// Observer-Rückruf nicht erneut aufgerufen werden; reine Statusabfragen sind erlaubt.
// Ein neuer Lauf braucht eine neue Session; dieselbe Session startet nur einmal.
} // namespace sim::source

#endif // SIM_SOURCE_BACKEND_HPP
