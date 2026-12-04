#include <algorithm>
#include <atomic>
#include <cstdio>
#include <cstring>
#include <memory>
#include <sim/plugin/abi.h>
#include <stdexcept>
#include <string>

namespace
{
// Dieses Backend testet die technische Schicht. Es erzeugt KEINE SE-Objekte und
// behauptet keine Entitäts-, Wetter- oder Kommunikationsschnittstelle.
// Die deterministischen Diagnosen machen Laden, Poll-Budget und Lebensdauer
// ohne SEN-Netzwerk überprüfbar.
struct Backend
{
  std::string source_id;
  SimSinkV1 sink{};
  bool started = false, stopped = false, fail_start = false;
  unsigned phase = 0;
  std::uint64_t sequence = 0, heartbeat = 0;
};

int error(SimErrorV1* target, int code, const char* text) noexcept
{
  if (target)
  {
    target->code = code;
    std::snprintf(target->message, sizeof(target->message), "%s", text);
  }
  return code;
}

void* SIM_PLUGIN_CALL create(const SimConfigV1* config, SimErrorV1* result) noexcept
{
  try
  {
    if (!config || config->struct_size < sizeof(SimConfigV1) || !config->source_id || !*config->source_id ||
        (config->option_count && !config->options))
      throw std::runtime_error("Ungültige Konfiguration.");
    auto backend = std::make_unique<Backend>();
    backend->source_id = config->source_id;
    for (uint32_t n = 0; n < config->option_count; ++n)
    {
      const auto& option = config->options[n];
      if (!option.key || !option.value)
        throw std::runtime_error("Ungültige Option.");
      if (std::strcmp(option.key, "fail_start") == 0)
        backend->fail_start = std::strcmp(option.value, "true") == 0;
      else
        throw std::runtime_error("Unbekannte Test-Backend-Option.");
    }
    return backend.release();
  }
  catch (const std::exception& e)
  {
    error(result, SIM_INVALID_ARGUMENT, e.what());
    return nullptr;
  }
  catch (...)
  {
    error(result, SIM_INTERNAL_ERROR, "create fehlgeschlagen.");
    return nullptr;
  }
}

void SIM_PLUGIN_CALL destroy(void* handle) noexcept
{
  delete static_cast<Backend*>(handle);
}

int32_t SIM_PLUGIN_CALL set_sink(void* handle, const SimSinkV1* sink, SimErrorV1* result) noexcept
{
  if (!handle)
    return error(result, SIM_INVALID_ARGUMENT, "Handle fehlt.");
  auto& b = *static_cast<Backend*>(handle);
  if (sink && (sink->struct_size < sizeof(SimSinkV1) || !sink->status || !sink->diagnostic))
    return error(result, SIM_INVALID_ARGUMENT, "Sink unvollständig.");
  // Die Struktur wird kopiert; ihr Speicher gehört dem Host und kann nach der
  // Rückkehr verschwinden. user bleibt gemäß Vertrag bis stop gültig.
  b.sink = sink ? *sink : SimSinkV1{};
  return SIM_OK;
}

int32_t SIM_PLUGIN_CALL start(void* handle, SimErrorV1* result) noexcept
{
  if (!handle)
    return error(result, SIM_INVALID_ARGUMENT, "Handle fehlt.");
  auto& b = *static_cast<Backend*>(handle);
  if (b.started || b.stopped)
    return error(result, SIM_INVALID_STATE, "Session ist einmalig.");
  b.started = true;
  if (b.fail_start)
    return error(result, SIM_INTERNAL_ERROR, "Absichtlich fehlgeschlagener Teststart.");
  return SIM_OK;
}

int32_t SIM_PLUGIN_CALL poll(void* handle, uint32_t maximum, uint32_t* emitted, SimErrorV1* result) noexcept
{
  try
  {
    if (!handle || !emitted || maximum == 0 || maximum > SIM_POLL_LIMIT)
      return error(result, SIM_INVALID_ARGUMENT, "Ungültiges Poll-Budget.");
    auto& b = *static_cast<Backend*>(handle);
    *emitted = 0;
    if (!b.started || b.stopped)
      return error(result, SIM_INVALID_STATE, "Backend läuft nicht.");
    // Ein Poll-Budget begrenzt Arbeit. Nicht ausgelieferte Statusphasen
    // bleiben für den nächsten Aufruf erhalten; sie werden nicht überschrieben.
    while (*emitted < maximum)
    {
      if (b.phase < 2)
      {
        if (!b.sink.status)
          break;
        const bool ready = b.phase == 1;
        SimStatusV1 state{sizeof(SimStatusV1),
                          ready ? SIM_READY : SIM_STARTING,
                          1,
                          ++b.sequence,
                          ready ? "Test backend ready" : "Test backend starting"};
        b.sink.status(b.sink.user, &state);
        ++b.phase;
        ++*emitted;
      }
      else
      {
        if (!b.sink.diagnostic)
          break;
        const auto detail = b.source_id + " heartbeat " + std::to_string(++b.heartbeat);
        SimDiagnosticV1 diagnostic{
          sizeof(SimDiagnosticV1), SIM_INFO, 1, ++b.sequence, "test.heartbeat", detail.c_str()};
        b.sink.diagnostic(b.sink.user, &diagnostic);
        ++*emitted;
        // Pro poll maximal ein Heartbeat. So bleibt das Beispiel gut
        // nachvollziehbar und simuliert keinen unbegrenzten Datenstrom.
        break;
      }
    }
    return SIM_OK;
  }
  catch (const std::exception& e)
  {
    return error(result, SIM_INTERNAL_ERROR, e.what());
  }
  catch (...)
  {
    return error(result, SIM_INTERNAL_ERROR, "poll fehlgeschlagen.");
  }
}

int32_t SIM_PLUGIN_CALL stop(void* handle, SimErrorV1* result) noexcept
{
  if (!handle)
    return error(result, SIM_INVALID_ARGUMENT, "Handle fehlt.");
  auto& b = *static_cast<Backend*>(handle);
  b.stopped = true;
  b.sink = {};
  return SIM_OK;
}

const SimBackendApiV1 api{sizeof(SimBackendApiV1),
                          SIM_BACKEND_ABI_V1,
                          "sim.backend.test",
                          "test",
                          &create,
                          &destroy,
                          &set_sink,
                          &start,
                          &poll,
                          &stop};
} // namespace

extern "C" SIM_PLUGIN_EXPORT const SimBackendApiV1* SIM_PLUGIN_CALL sim_backend_get_api(uint32_t requested)
{
  return requested == SIM_BACKEND_ABI_V1 ? &api : nullptr;
}
