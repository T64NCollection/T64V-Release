#ifndef T64V_ORIGINAL_UPDATE_CALLEE14604_EQUAL_RETURN_H
#define T64V_ORIGINAL_UPDATE_CALLEE14604_EQUAL_RETURN_H
#include "scene_update_callee14604_selected.h"
#include <stdint.h>
/* M104 actual owner N64 ROM 0x800146B8..0x800146C4
 * BEQL taken + delay-slot LW RA then real 0x800147D4..0x800147DC
 * SP restore/JR/NOP, returning original 0x80015588.
 * Only mode<2, 1/2/4/8 selected player and original equal
 * signed16 scene+0x22/scene+0x24 condition; no RNG call or
 * remaining non-equal source function is implemented. */
typedef struct {
    T64VOriginalUpdateCallee14604Selected selected;
    uint8_t source_scene22_be2[2];
    uint32_t source_return_v0;
    uint32_t source_return_ra;
    uint32_t source_return_sp;
    uint32_t source_stop_pc;
} T64VOriginalUpdateCallee14604EqualReturn;
int t64v_original_update_callee14604_equal_return(
    T64VOriginalUpdateCallee14604EqualReturn *s);
#endif
