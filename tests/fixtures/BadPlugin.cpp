#include <sim/plugin/abi.h>

namespace
{
struct Instance
{
  SimSinkV1 sink{};
};

[[maybe_unused]] void* SIM_PLUGIN_CALL create(const SimConfigV1*, SimErrorV1*)
{
  return new Instance;
}

[[maybe_unused]] void SIM_PLUGIN_CALL destroy(void* p)
{
  delete static_cast<Instance*>(p);
}

[[maybe_unused]] int32_t SIM_PLUGIN_CALL sink(void* p, const SimSinkV1* s, SimErrorV1*)
{
  static_cast<Instance*>(p)->sink = s ? *s : SimSinkV1{};
  return SIM_OK;
}

[[maybe_unused]] int32_t SIM_PLUGIN_CALL ok(void*, SimErrorV1*)
{
  return SIM_OK;
}

[[maybe_unused]] int32_t SIM_PLUGIN_CALL poll(void* p, uint32_t maximum, uint32_t* emitted, SimErrorV1*)
{
  [[maybe_unused]] auto& i = *static_cast<Instance*>(p);
  (void)maximum;
  *emitted = 0;
#if defined(SIM_FIXTURE_wrong_count)
  *emitted = 1; // Behauptet eine Nachricht, obwohl kein Rückruf stattfand.
#elif defined(SIM_FIXTURE_old_sequence)
  SimStatusV1 value{sizeof(SimStatusV1), SIM_READY, 1, 1, "same sequence again"};
  i.sink.status(i.sink.user, &value);
  *emitted = 1;
#elif defined(SIM_FIXTURE_terminal)
  SimStatusV1 value{sizeof(SimStatusV1), SIM_STOPPED, 1, 1, "backend stopped itself"};
  i.sink.status(i.sink.user, &value);
  *emitted = 1;
#elif defined(SIM_FIXTURE_wrong_message)
  SimStatusV1 value{sizeof(SimStatusV1), 99, 1, 1, "invalid state"};
  i.sink.status(i.sink.user, &value);
  *emitted = 1;
#elif defined(SIM_FIXTURE_overflow)
  for (uint32_t n = 0; n < maximum + 1; ++n)
  {
    SimStatusV1 value{sizeof(SimStatusV1), SIM_READY, 1, n + 1, "overflow"};
    i.sink.status(i.sink.user, &value);
    ++*emitted;
  }
#endif
  return SIM_OK;
}
} // namespace
#if defined(SIM_FIXTURE_missing_entry)
extern "C" SIM_PLUGIN_EXPORT int SIM_PLUGIN_CALL unrelated_symbol()
{
  return 1;
}
#else
extern "C" SIM_PLUGIN_EXPORT const SimBackendApiV1* SIM_PLUGIN_CALL sim_backend_get_api(uint32_t)
{
#if defined(SIM_FIXTURE_short_table)
  // Die gemeldete Größe reicht nur für den Header. Der Host muss diese
  // Prüfung vor dem Lesen anderer Tabellenfelder durchführen.
  static const SimBackendApiV1 short_api{
    8, SIM_BACKEND_ABI_V1, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr};
  return &short_api;
#else
  static const SimBackendApiV1 api{sizeof(SimBackendApiV1),
#if defined(SIM_FIXTURE_wrong_abi)
                                   999,
#else
                                   SIM_BACKEND_ABI_V1,
#endif
                                   "sim.bad.fixture",
                                   "test",
#if defined(SIM_FIXTURE_incomplete)
                                   nullptr,
#else
                                   &create,
#endif
                                   &destroy,
                                   &sink,
                                   &ok,
                                   &poll,
                                   &ok};
  return &api;
#endif
}
#endif
