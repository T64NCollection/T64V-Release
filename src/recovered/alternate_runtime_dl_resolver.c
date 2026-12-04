#include "alternate_runtime_dl_resolver.h"
#include "alternate_dynamic_dl_table.h"
int t64v_alternate_runtime_dl_resolve(uint32_t table_base,
    uint32_t selector, uint32_t max_entries, T64VRuntimeRead32 read32,
    void *context, uint32_t *out_pointer)
{
    uint32_t ptr;
    if (read32 == NULL || out_pointer == NULL || selector >= max_entries ||
        (table_base & 3U) != 0U ||
        selector > (UINT32_MAX - table_base)/4U) return -1;
    if (read32(context,t64v_alternate_dynamic_dl_word_address(
            table_base,selector),&ptr) != 0) return -1;
    if (ptr == 0U) { *out_pointer = 0U; return 1; }
    if ((ptr & 7U) != 0U || ptr < UINT32_C(0x80000000) ||
        ptr > UINT32_C(0x807FFFF8)) return -1;
    *out_pointer = ptr;
    return 0;
}
