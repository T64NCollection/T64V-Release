#ifndef T64V_BOOT_CONTEXT_M615_H
#define T64V_BOOT_CONTEXT_M615_H
#include "t64v_rom_reader.h"
/* Context A 17EF8..18400: original retained resources, 97x16 glyph
 * table, ten texture lists. The later string/table init is not included.
 * Source payload guest addresses are explicit allocator results, not host
 * pointers. Payload 6 is released by this source interval. */
typedef struct {
    uint32_t resource_guest[7],copy_guest,command_guest;
} T64VBootContextPlanM615;
typedef struct {
    T64VBootContextPlanM615 plan;
    uint8_t glyph_payload[2414],glyph[97][16];
    uint8_t direct[4][6528],direct_tail[3072];
    uint8_t copied[3200],commands[560];
    uint32_t command_table[10],released_guest;
} T64VBootContextAM615;
int t64v_rom_boot_context_a_m615(T64VRom *,const T64VBootContextPlanM615 *,T64VBootContextAM615 *);
/* Context B prefix 20A28..20A64: exact original 32x64 byte pattern at
 * 800DEDC0. Subsequent context B resource allocations remain separate. */
int t64v_boot_context_b_pattern_m615(uint8_t [2048]);
#endif
