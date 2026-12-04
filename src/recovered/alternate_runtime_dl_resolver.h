#ifndef T64V_ALTERNATE_RUNTIME_DL_RESOLVER_H
#define T64V_ALTERNATE_RUNTIME_DL_RESOLVER_H
#include <stddef.h>
#include <stdint.h>
/* Original N64 RAM, not static ROM. A caller-provided read32 callback
 * retrieves big-endian decoded 32-bit words at runtime addresses.
 * 0: success, 1: original null entry, -1: invalid/unreadable.
 * No allocation, ROM assets, or graphics calls. */
typedef int (*T64VRuntimeRead32)(void *context, uint32_t address,
                                  uint32_t *word);
int t64v_alternate_runtime_dl_resolve(uint32_t table_base,
    uint32_t selector, uint32_t max_entries, T64VRuntimeRead32 read32,
    void *context, uint32_t *out_pointer);
#endif
