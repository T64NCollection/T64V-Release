#ifndef T64V_ORIGINAL_UPDATE_14604_GRID_WORD_COMMIT_H
#define T64V_ORIGINAL_UPDATE_14604_GRID_WORD_COMMIT_H
#include "scene_update_callee14604_grid_table.h"
#include <stdint.h>
/* M109 original selected-player non-equal mode<2 source branch:
 * original 0x80014604..0x8001473C complete first player selector
 * and 4x4 grid counter -> real 12-entry table; source 0x147BC..
 * 0x147DC word at pointer+4*counter and original global
 * 0x800DD554 SW, RA/SP restore and JR/NOP to parent0x80015588.
 * The 32 source words are supplied from authenticated OWNER ROM at
 * runtime; no original table/ROM code/media embedded. */
typedef struct {
    T64VOriginalUpdateCallee14604GridTable lookup;
    uint32_t source_selected_table_words32[32];
    uint32_t source_global_800dd554;
    uint32_t source_return_v0;
    uint32_t source_return_ra;
    uint32_t source_return_sp;
    uint32_t source_stop_pc;
} T64VOriginalUpdateCallee14604GridWordCommit;
int t64v_original_update_callee14604_grid_word_commit(
    T64VOriginalUpdateCallee14604GridWordCommit *s);
#endif
