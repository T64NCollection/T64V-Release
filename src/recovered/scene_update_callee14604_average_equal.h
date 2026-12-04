#ifndef T64V_ORIGINAL_UPDATE_14604_AVERAGE_EQUAL_H
#define T64V_ORIGINAL_UPDATE_14604_AVERAGE_EQUAL_H
#include "scene_update_callee14604_player_average.h"
#include <stdint.h>
/* M106 original N64 source 0x80014604 mode>=2 four active-player
 * signed BE16 sum/DIV20, then 0x800146B8 signed LH scene+0x24,
 * 0x146BC LH scene+0x22, equal BEQL0x146C0 delay RA LW,
 * 0x147D4 SP+24 JR/NOP to genuine parent PC 0x80015588.
 * Only EQUAL path; other original branches/RNG remain outside. */
typedef struct {
    T64VOriginalUpdateCallee14604PlayerAverage average;
    uint8_t source_scene22_be2[2];
    uint32_t source_return_v0;
    uint32_t source_return_ra;
    uint32_t source_return_sp;
    uint32_t source_stop_pc;
} T64VOriginalUpdateCallee14604AverageEqual;
int t64v_original_update_callee14604_average_equal(
    T64VOriginalUpdateCallee14604AverageEqual *s);
#endif
