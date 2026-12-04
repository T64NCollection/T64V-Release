#ifndef T64V_BOOT_CONTEXT_TAIL_M622_H
#define T64V_BOOT_CONTEXT_TAIL_M622_H
#include "t64v_rom_reader.h"
typedef struct {
    uint32_t command_guest[3],pixel_guest[3],source_guest[3];
    uint8_t indexed_initial[27648]; /* original caller allocation: eight untouched bytes per row */
} T64VBootContextTailPlanM622;
typedef struct {
    uint8_t rgba[2][23040],rgba_commands[2][520],indexed[27648],indexed_commands[1056],palette[512];
    uint32_t rgba_table[2],indexed_table[3],released[3];
} T64VBootContextTailM622;
/* Context B final 21298..220C0; explicit virtual allocation addresses.
 * Preserve initial bytes in the indexed arena where source never writes. */
int t64v_rom_boot_context_tail_m622(T64VRom *,const T64VBootContextTailPlanM622 *,T64VBootContextTailM622 *);
#endif
