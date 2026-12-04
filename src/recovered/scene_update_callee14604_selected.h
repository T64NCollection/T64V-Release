#ifndef T64V_ORIGINAL_UPDATE_CALLEE14604_SELECTED_H
#define T64V_ORIGINAL_UPDATE_CALLEE14604_SELECTED_H
#include "scene_update_callee14604_prefix.h"
#include <stdint.h>
/* Original owner-ROM mode<2/selected-player path through
 * 0x80014604 original 0x1445C JAL and 0x8001462C LW scene a1,
 * source 0x80014630 signed LH player+0x32E,
 * 0x80014634 J 0x800146B8 and SH scene+0x24 in J delay slot.
 * Stops at original 0x800146B8, not whole Nintendo callee. */
typedef struct {
    T64VOriginalUpdateCallee14604Prefix prefix;
    uint8_t source_player32e_be2[4][2];
    uint8_t source_scene24_be2[2];
    uint32_t source_stop_pc;
} T64VOriginalUpdateCallee14604Selected;
int t64v_original_update_callee14604_selected(
    T64VOriginalUpdateCallee14604Selected *s);
#endif
