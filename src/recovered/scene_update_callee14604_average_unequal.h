#ifndef T64V_ORIGINAL_UPDATE_14604_AVERAGE_UNEQUAL_H
#define T64V_ORIGINAL_UPDATE_14604_AVERAGE_UNEQUAL_H
#include "scene_update_callee14604_player_average.h"
#include <stdint.h>
/* M110 actual owner N64 source mode>=2 signed-player aggregate:
 * from original0x800146B8 through unequal0x146C0 BEQL annul,
 * source scene+0x22 SH at0x146CC, signed mode BEQZ original
 * taken0x146D4 and delay NOP, STOP at real RNG JAL0x14740.
 * Real RNG call and subsequent table/global commit are outside. */
typedef struct {
    T64VOriginalUpdateCallee14604PlayerAverage average;
    uint8_t source_scene22_be2[2];
    uint32_t source_cpu_v0_after_branch;
    uint32_t source_cpu_v1_sum;
    uint32_t source_stop_pc;
} T64VOriginalUpdateCallee14604AverageUnequal;
int t64v_original_update_callee14604_average_unequal(
    T64VOriginalUpdateCallee14604AverageUnequal *s);
#endif
