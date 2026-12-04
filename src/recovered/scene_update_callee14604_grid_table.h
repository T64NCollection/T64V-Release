#ifndef T64V_ORIGINAL_UPDATE_14604_GRID_TABLE_H
#define T64V_ORIGINAL_UPDATE_14604_GRID_TABLE_H
#include "scene_update_callee14604_unequal_grid.h"
#include <stdint.h>
/* M108 original owner N64 ROM update helper mode<2 non-equal
 * original 4x4 scene grid counter, then original 0x80014714..
 * 0x8001473C table indexed LW with J delay from original 12
 * genuine aligned pointer rows at original RAM 0x80041D10.
 * Test STOP at original 0x800147BC, before list lookup and return.
 * Row3 pointers NOT authenticated; reject. ROM table not embedded. */
typedef struct {
    T64VOriginalUpdateCallee14604UnequalGrid grid;
    uint32_t source_owner_table_ptrs12[12];
    uint32_t source_selected_a2;
    uint32_t source_stop_pc;
} T64VOriginalUpdateCallee14604GridTable;
int t64v_original_update_callee14604_grid_table(
    T64VOriginalUpdateCallee14604GridTable *s);
#endif
