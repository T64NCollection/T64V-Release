#ifndef T64V_ORIGINAL_UPDATE_CALLEE14604_PLAYER_AVERAGE_H
#define T64V_ORIGINAL_UPDATE_CALLEE14604_PLAYER_AVERAGE_H
#include "scene_update_callee14604_prefix.h"
#include <stdint.h>
/* M105 authenticated owner N64 ROM source 0x80014604..0x800146B4
 * mode signed16 scene+4 >=2 branch through four original player
 * pointers status+0x314 and signed BE16 +0x338 accumulation, original
 * signed DIV 20 / MFLO, and SH result to source scene+0x24.
 * Stop before common original 0x800146B8. No original RNG used. */
typedef struct {
    T64VOriginalUpdateCallee14604Prefix prefix;
    uint8_t source_player_status314[4];
    uint8_t source_player338_be2[4][2];
    uint8_t source_scene24_be2[2];
    uint32_t source_cpu_sum_v1;
    uint32_t source_cpu_last_v0;
    uint32_t source_stop_pc;
} T64VOriginalUpdateCallee14604PlayerAverage;
int t64v_original_update_callee14604_player_average(
    T64VOriginalUpdateCallee14604PlayerAverage *s);
#endif
