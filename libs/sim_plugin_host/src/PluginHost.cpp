#include <algorithm>
#include <cstring>
#include <exception>
#include <iterator>
#include <map>
#include <mutex>
#include <sim/plugin/abi.h>
#include <sim/plugin_host/PluginHost.hpp>
#include <thread>
#include <vector>
#ifdef _WIN32
#define NOMINMAX
#include <windows.h>
#else
#include <dlfcn.h>
#endif

namespace sim::plugin_host
{
namespace
{
using namespace source;

struct Module
{
  const SimBackendApiV1* api{};
  BackendDescriptor descriptor;
  // Absichtlich kein dlclose/FreeLibrary im Destruktor: selbst nach dem letzten
  // Objekt können später SEN-Typregistrierungen auf Plugin-Code verweisen.
  // Die Betriebssystem-Ressource wird erst beim Prozessende freigegeben.
#ifdef _WIN32
  HMODULE handle{};
#else
  void* handle{};
#endif
};

struct Registry
{
  std::mutex mutex;
  std::map<std::filesystem::path, std::shared_ptr<Module>> modules;
};

Registry& registry()
{
  static Registry instance;
  return instance;
}

std::string message(const SimErrorV1& error, const char* operation)
{
  // Selbst ein fehlerhaftes Plugin ohne abschließendes Nullbyte darf unseren
  // Fehlertext nicht über das fest vereinbarte Pufferende hinaus lesen lassen.
  const auto end = std::find(std::begin(error.message), std::end(error.message), '\0');
  return std::string(operation) + ": " + std::string(error.message, end);
}

std::shared_ptr<Module> load(const std::filesystem::path& path)
{
  const auto key = std::filesystem::canonical(path);
  auto& r = registry();
  std::lock_guard<std::mutex> lock(r.mutex);
  const auto existing = r.modules.find(key);
  if (existing != r.modules.end())
  {
    if (!existing->second->api)
      throw BackendError("Plugin wurde bereits als inkompatibel erkannt.");
    return existing->second;
  }
  auto module = std::make_shared<Module>();
#ifdef _WIN32
  module->handle = LoadLibraryW(key.c_str());
  if (!module->handle)
    throw BackendError("Bibliothek kann nicht geladen werden: Win32 " + std::to_string(GetLastError()));
  auto entry = reinterpret_cast<SimBackendGetApi>(GetProcAddress(module->handle, SIM_BACKEND_ENTRY));
#else
  // RTLD_LOCAL hält Symbole eines Plugins aus dem globalen Namensraum heraus.
  // RTLD_NOW meldet fehlende Abhängigkeiten direkt beim Laden statt viel später.
  module->handle = dlopen(key.c_str(), RTLD_NOW | RTLD_LOCAL);
  if (!module->handle)
    throw BackendError(std::string("Bibliothek kann nicht geladen werden: ") + dlerror());
  auto entry = reinterpret_cast<SimBackendGetApi>(dlsym(module->handle, SIM_BACKEND_ENTRY));
#endif
  // Auch eine bereits geladene, aber inkompatible Bibliothek bleibt gepinnt.
  // Ihre C++-Initialisierer können bereits beim Laden ausgeführt worden sein.
  r.modules.emplace(key, module);
  if (!entry)
    throw BackendError("Plugin-Einstiegspunkt fehlt.");
  const auto* api = entry(SIM_BACKEND_ABI_V1);
  if (!api || api->struct_size < sizeof(SimBackendApiV1) || api->abi_version != SIM_BACKEND_ABI_V1)
    throw BackendError("Plugin-ABI oder Tabellengröße ist inkompatibel.");
  if (!api->plugin_id || !*api->plugin_id || !api->backend_kind || !*api->backend_kind || !api->create ||
      !api->destroy || !api->set_sink || !api->start || !api->poll || !api->stop)
    throw BackendError("Plugin-Tabelle ist unvollständig.");
  module->descriptor = {api->plugin_id, api->backend_kind};
  module->api = api;
  return module;
}

SourceState state_from_abi(uint32_t value)
{
  // Eigene Enum-Werte müssen nicht dieselben Zahlen wie das binäre SDK haben.
  switch (value)
  {
  case SIM_CREATED:
    return SourceState::Created;
  case SIM_STARTING:
    return SourceState::Starting;
  case SIM_READY:
    return SourceState::Ready;
  case SIM_STOPPED:
    return SourceState::Stopped;
  case SIM_FAILED:
    return SourceState::Failed;
  default:
    throw BackendError("Unbekannter Plugin-Status.");
  }
}

Severity severity_from_abi(uint32_t value)
{
  switch (value)
  {
  case SIM_INFO:
    return Severity::Info;
  case SIM_WARNING:
    return Severity::Warning;
  case SIM_ERROR:
    return Severity::Error;
  default:
    throw BackendError("Unbekannter Diagnosegrad.");
  }
}

class Session final : public IBackendSession
{
public:
  Session(std::shared_ptr<Module> module, const BackendConfig& config)
    : module_(std::move(module))
    , owner_(std::this_thread::get_id())
  {
    if (config.source.value.empty() || config.source.value.find('\0') != std::string::npos)
      throw BackendError("SourceId darf nicht leer sein.");
    last_.source = config.source;
    std::vector<SimOptionV1> options;
    for (const auto& [key, value] : config.options)
    {
      if (key.empty() || key.find('\0') != std::string::npos || value.find('\0') != std::string::npos)
        throw BackendError("Ungültige Option mit leerem Schlüssel / Nullbyte.");
      options.push_back({key.c_str(), value.c_str()});
    }
    if (options.size() > 1024)
      throw BackendError("Zu viele Backend-Optionen.");
    SimConfigV1 abi{
      sizeof(SimConfigV1), config.source.value.c_str(), options.data(), static_cast<uint32_t>(options.size())};
    SimErrorV1 error{};
    handle_ = module_->api->create(&abi, &error);
    if (!handle_)
      throw BackendError(message(error, "create"));
  }

  ~Session() override
  {
    // Auch Zerstörung ist Teil des Thread-Vertrags. Eine falsche Verwendung
    // ist ein Programmierfehler; aus einem Destruktor dürfen wir nicht werfen.
    if (owner_ != std::this_thread::get_id() || in_poll_)
      std::terminate();
    cleanup();
  }

  BackendDescriptor descriptor() const override
  {
    require_owner();
    return module_->descriptor;
  }

  SourceStatus status() const override
  {
    require_owner();
    return last_;
  }

  void start(IBackendObserver& observer) override
  {
    require_idle();
    if (start_attempted_ || stopped_)
      throw BackendError("Eine Session darf nur einmal gestartet werden.");
    start_attempted_ = true;
    observer_ = &observer;
    SimSinkV1 sink{sizeof(SimSinkV1), this, &on_status, &on_diagnostic};
    SimErrorV1 error{};
    if (module_->api->set_sink(handle_, &sink, &error) != SIM_OK)
    {
      fail();
      throw BackendError(message(error, "set_sink"));
    }
    if (module_->api->start(handle_, &error) != SIM_OK)
    {
      fail();
      throw BackendError(message(error, "start"));
    }
    running_ = true;
    last_.state = SourceState::Starting;
    last_.detail = "Backend starting";
  }

  std::size_t poll(std::size_t limit) override
  {
    require_idle();
    if (!running_)
      throw BackendError("poll benötigt eine laufende Session.");
    if (limit == 0 || limit > SIM_POLL_LIMIT)
      throw BackendError("poll-Budget muss zwischen 1 und 256 liegen.");
    budget_ = limit;
    callbacks_ = 0;
    callback_error_ = nullptr;
    in_poll_ = true;
    uint32_t reported = 0;
    SimErrorV1 error{};
    const auto result = module_->api->poll(handle_, static_cast<uint32_t>(limit), &reported, &error);
    in_poll_ = false;
    // Rückrufe können Benutzercode erreichen. Eine dort geworfene Exception
    // wird im Trampolin abgefangen und erst hier, wieder im Host, behandelt.
    if (callback_error_)
    {
      auto failure = callback_error_;
      fail();
      try
      {
        std::rethrow_exception(failure);
      }
      catch (const std::exception& e)
      {
        throw BackendError(std::string("Observer/Plugin-Vertrag fehlgeschlagen: ") + e.what());
      }
      catch (...)
      {
        throw BackendError("Observer warf eine unbekannte Exception.");
      }
    }
    if (result != SIM_OK)
    {
      fail();
      throw BackendError(message(error, "poll"));
    }
    if (reported != callbacks_)
    {
      fail();
      throw BackendError("Plugin meldet eine falsche Callback-Anzahl.");
    }
    // Ein terminaler Backend-Status beendet auch die Host-Session. Sonst
    // könnte ein Scheduler nach einer bestätigten Beendigung weiter pollen.
    if (last_.state == SourceState::Failed)
    {
      const auto detail = last_.detail;
      fail();
      throw BackendError("Backend meldet Fehler: " + detail);
    }
    if (last_.state == SourceState::Stopped)
    {
      stop();
    }
    return callbacks_;
  }

  void stop() override
  {
    require_idle();
    if (stopped_)
      return;
    stopped_ = true;
    observer_ = nullptr;
    SimErrorV1 detach_error{}, stop_error{};
    // Erst den Rückkanal schließen, dann Produzenten beenden. Im späteren
    // SEN-Plugin muss stop intern Runner/Callbacks vollständig auslaufen lassen.
    const auto detached = module_->api->set_sink(handle_, nullptr, &detach_error);
    const auto result = module_->api->stop(handle_, &stop_error);
    running_ = false;
    if (result != SIM_OK || detached != SIM_OK)
    {
      last_.state = SourceState::Failed;
      throw BackendError(result != SIM_OK ? message(stop_error, "stop") : message(detach_error, "set_sink"));
    }
    if (last_.state != SourceState::Failed)
    {
      last_.state = SourceState::Stopped;
      last_.detail = "Backend stopped";
    }
  }

private:
  void accept_status_sequence(const SimStatusV1& status)
  {
    const auto epoch = status.epoch;
    const auto sequence = status.sequence;
    if (epoch == 0 || epoch < epoch_)
      throw BackendError("Veraltete oder ungültige Epoch.");
    if (epoch > epoch_)
    {
      epoch_ = epoch;
      sequence_ = 0;
    }
    if (sequence == 0 || sequence <= sequence_)
      throw BackendError("Veraltete Statussequenz.");
    sequence_ = sequence;
  }

  void require_owner() const
  {
    if (owner_ != std::this_thread::get_id())
      throw BackendError("Session im falschen Thread verwendet.");
  }

  void require_idle() const
  {
    require_owner();
    if (in_poll_)
      throw BackendError("Keine reentranten Session-Aufrufe aus Observern.");
  }

  void cleanup() noexcept
  {
    observer_ = nullptr;
    if (handle_)
    {
      SimErrorV1 ignored{};
      module_->api->set_sink(handle_, nullptr, &ignored);
      module_->api->stop(handle_, &ignored);
      module_->api->destroy(handle_);
      handle_ = nullptr;
    }
  }

  void fail() noexcept
  {
    observer_ = nullptr;
    running_ = false;
    stopped_ = true;
    last_.state = SourceState::Failed;
    last_.detail = "Backend session failed";
    SimErrorV1 ignored{};
    module_->api->set_sink(handle_, nullptr, &ignored);
    module_->api->stop(handle_, &ignored);
  }

  template <class F> void deliver(F&& action) noexcept
  {
    try
    {
      if (!in_poll_)
        throw BackendError("Callback außerhalb von poll.");
      ++callbacks_;
      if (callbacks_ > budget_)
        throw BackendError("Plugin überschreitet das Callback-Budget.");
      if (!callback_error_ && observer_)
        action();
    }
    catch (...)
    {
      if (!callback_error_)
        callback_error_ = std::current_exception();
    }
  }

  static void SIM_PLUGIN_CALL on_status(void* user, const SimStatusV1* value) noexcept
  {
    auto& self = *static_cast<Session*>(user);
    self.deliver([&] {
      if (!value || value->struct_size < sizeof(SimStatusV1) || value->state > SIM_FAILED || !value->detail)
        throw BackendError("Ungültige Statusnachricht.");
      self.accept_status_sequence(*value);
      self.last_ = {self.last_.source, value->epoch, value->sequence, state_from_abi(value->state), value->detail};
      self.observer_->on_status(self.last_);
    });
  }

  static void SIM_PLUGIN_CALL on_diagnostic(void* user, const SimDiagnosticV1* value) noexcept
  {
    auto& self = *static_cast<Session*>(user);
    self.deliver([&] {
      if (!value || value->struct_size < sizeof(SimDiagnosticV1) || value->severity > SIM_ERROR || !value->code ||
          !value->detail)
        throw BackendError("Ungültige Diagnose.");
      if (value->sequence <= self.sequence_ || value->epoch == 0)
        throw BackendError("Ungültige Quellensequenz/Epoch.");
      self.sequence_ = value->sequence;
      // Eigene Strings kopieren: der Plugin-Puffer darf nach Rückkehr des
      // Callbacks sofort wiederverwendet oder zerstört werden.
      Diagnostic copied{self.last_.source,
                        value->epoch,
                        value->sequence,
                        severity_from_abi(value->severity),
                        value->code,
                        value->detail};
      self.observer_->on_diagnostic(copied);
    });
  }

  std::shared_ptr<Module> module_;
  void* handle_{};
  std::thread::id owner_;
  IBackendObserver* observer_{};
  SourceStatus last_;
  std::uint64_t sequence_{}, epoch_{};
  std::size_t budget_{}, callbacks_{};
  bool start_attempted_{false}, running_{false}, stopped_{false}, in_poll_{false};
  std::exception_ptr callback_error_;
};
} // namespace

std::unique_ptr<source::IBackendSession> PluginHost::create(const std::filesystem::path& library,
                                                            const source::BackendConfig& config) const
{
  return std::make_unique<Session>(load(library), config);
}

std::size_t PluginHost::loaded_library_count()
{
  auto& r = registry();
  std::lock_guard<std::mutex> lock(r.mutex);
  return r.modules.size();
}
} // namespace sim::plugin_host
