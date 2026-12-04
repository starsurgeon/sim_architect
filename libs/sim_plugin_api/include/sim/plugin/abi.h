#ifndef SIM_PLUGIN_ABI_H
#define SIM_PLUGIN_ABI_H
#include <stddef.h>
#include <stdint.h>

/* Dies ist die binäre Integrationsgrenze. C++-Objekte, STL-Container und
 * Exceptions bleiben auf ihrer jeweiligen Seite. extern "C" allein würde
 * diese Regel noch nicht erfüllen; auch die Parameter müssen C-kompatibel sein.
 * Das quellenneutrale C++-API ist davon getrennt in sim_source_api definiert.
 */
#if defined(_WIN32)
#if defined(SIM_BUILDING_BACKEND)
#define SIM_PLUGIN_EXPORT __declspec(dllexport)
#else
#define SIM_PLUGIN_EXPORT
#endif
#define SIM_PLUGIN_CALL __cdecl
#else
#define SIM_PLUGIN_EXPORT __attribute__((visibility("default")))
#define SIM_PLUGIN_CALL
#endif
#ifdef __cplusplus
extern "C" {
#endif
#define SIM_BACKEND_ABI_V1 1u
#define SIM_BACKEND_ENTRY "sim_backend_get_api"
#define SIM_POLL_LIMIT 256u

enum SimStateV1
{
  SIM_CREATED = 0,
  SIM_STARTING = 1,
  SIM_READY = 2,
  SIM_STOPPED = 3,
  SIM_FAILED = 4
};

enum SimSeverityV1
{
  SIM_INFO = 0,
  SIM_WARNING = 1,
  SIM_ERROR = 2
};

enum SimResultV1
{
  SIM_OK = 0,
  SIM_INVALID_ARGUMENT = 1,
  SIM_INVALID_STATE = 2,
  SIM_INTERNAL_ERROR = 3
};

typedef struct SimErrorV1
{
  int32_t code;
  char message[256];
} SimErrorV1;

typedef struct SimOptionV1
{
  const char* key;
  const char* value;
} SimOptionV1;

typedef struct SimConfigV1
{
  uint32_t struct_size;
  const char* source_id;
  const SimOptionV1* options;
  uint32_t option_count;
} SimConfigV1;

typedef struct SimStatusV1
{
  uint32_t struct_size;
  uint32_t state;
  uint64_t epoch;
  uint64_t sequence;
  const char* detail;
} SimStatusV1;

typedef struct SimDiagnosticV1
{
  uint32_t struct_size;
  uint32_t severity;
  uint64_t epoch;
  uint64_t sequence;
  const char* code;
  const char* detail;
} SimDiagnosticV1;

typedef void(SIM_PLUGIN_CALL* SimStatusCallbackV1)(void*, const SimStatusV1*);
typedef void(SIM_PLUGIN_CALL* SimDiagnosticCallbackV1)(void*, const SimDiagnosticV1*);

typedef struct SimSinkV1
{
  uint32_t struct_size;
  void* user;
  SimStatusCallbackV1 status;
  SimDiagnosticCallbackV1 diagnostic;
} SimSinkV1;

/* Vertragsregeln v1:
 * - create kopiert benötigte Konfiguration; alle übergebenen Strings sind UTF-8.
 * - Eine Session besitzt ihren Handle. Nur ihre Factory darf ihn zerstören.
 *   destroy beendet eigene Produzenten auch nach einem fehlgeschlagenen stop.
 *   stop ist auch vor start zulässig und bei Wiederholung erfolgreich.
 * - Callbacks erfolgen ausschließlich innerhalb poll(), niemals in start/stop.
 * - Nachrichten und Strings sind nur bis zur Rückkehr des Callbacks geliehen.
 * - max_events ist ein gemeinsames Budget für Status UND Diagnosen.
 * - Ein Null-Sink entfernt die Registrierung; stop wartet intern auf eigene
 *   Produzenten und garantiert, dass danach keine neuen Rückrufe entstehen.
 * - Kein Aufruf und kein Callback lässt eine C++-Exception diese Grenze passieren.
 * - Tabellen werden über ABI-Version und struct_size geprüft. v1 verlangt alle
 *   unten genannten Felder; inkompatible Änderungen brauchen eine neue ABI.
 */
typedef struct SimBackendApiV1
{
  uint32_t struct_size;
  uint32_t abi_version;
  const char* plugin_id;
  const char* backend_kind;
  void*(SIM_PLUGIN_CALL* create)(const SimConfigV1*, SimErrorV1*);
  void(SIM_PLUGIN_CALL* destroy)(void*);
  int32_t(SIM_PLUGIN_CALL* set_sink)(void*, const SimSinkV1*, SimErrorV1*);
  int32_t(SIM_PLUGIN_CALL* start)(void*, SimErrorV1*);
  int32_t(SIM_PLUGIN_CALL* poll)(void*, uint32_t, uint32_t*, SimErrorV1*);
  int32_t(SIM_PLUGIN_CALL* stop)(void*, SimErrorV1*);
} SimBackendApiV1;

typedef const SimBackendApiV1*(SIM_PLUGIN_CALL* SimBackendGetApi)(uint32_t);
SIM_PLUGIN_EXPORT const SimBackendApiV1* SIM_PLUGIN_CALL sim_backend_get_api(uint32_t requested_abi);
#ifdef __cplusplus
}
#endif
#endif
