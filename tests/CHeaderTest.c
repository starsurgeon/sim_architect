#include <sim/plugin/abi.h>
#include <stddef.h>
/* Dieser Test wird absichtlich als C11 kompiliert. Ein versehentliches
 * std::string oder ein C++-Sprachkonstrukt würde schon hier auffallen. */
_Static_assert(sizeof(uint32_t) == 4, "32-bit ABI integer required");
_Static_assert(sizeof(uint64_t) == 8, "64-bit ABI integer required");
_Static_assert(offsetof(SimBackendApiV1, struct_size) == 0, "Header must begin with size");
_Static_assert(offsetof(SimBackendApiV1, abi_version) == 4, "Version follows size");

int main(void)
{
  return SIM_BACKEND_ABI_V1 == 1u ? 0 : 1;
}
