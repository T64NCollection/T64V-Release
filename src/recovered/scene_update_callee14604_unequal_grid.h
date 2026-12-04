#ifndef T64V_ORIGINAL_UPDATE_14604_UNEQUAL_GRID_H
#define T64V_ORIGINAL_UPDATE_14604_UNEQUAL_GRID_H
#include "scene_update_callee14604_selected.h"
#include <stdint.h>
/* M107 bounded source mode<2 selected player, unequal signed
 * scene+0x22 versus newly selected scene+0x24. Original
 * source0x800146B8..0x80014710, with original BEQL annulment,
 * source SH scene+0x22, indexed 16-byte original scene grid
 * byte+0x158 and BNEZL delay-slot SB or wrapped-zero SB.
 * STOP BEFORE source0x80014714; original mode and indexing range
 * beyond modeled 4x4 source grid unsupported. */
typedef struct {
    T64VOriginalUpdateCallee14604Selected selected;
    uint8_t source_scene22_be2[2];
    uint8_t source_scene28_be2[2];
    uint8_t source_scene6_be2[2];
    uint8_t source_grid_0x158[16];
    uint32_t source_grid_byte_address; /* original SB target=CPU v0+0x158 */
    uint32_t source_cpu_v0_index_base; /* original register v0 */
    uint32_t source_grid_v1_result;
    uint32_t source_stop_pc;
} T64VOriginalUpdateCallee14604UnequalGrid;
int t64v_original_update_callee14604_unequal_grid(
    T64VOriginalUpdateCallee14604UnequalGrid *s);
#endif
