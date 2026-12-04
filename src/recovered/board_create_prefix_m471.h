#ifndef T64V_BOARD_CREATE_PREFIX_M471_H
#define T64V_BOARD_CREATE_PREFIX_M471_H
#include <stdint.h>
#include "scene_ready_update_m470.h"
/* Original case0 JAL 15104 -> 12A34..12AE0, including real global
 * RNG call. Caller supplies authenticated original layout pointer
 * table, mutable RNG seed and original global word at 800DDA20.
 * Stop before first board pointer read at 12AE4. */
typedef struct {
    uint32_t layout_table[4];
    uint32_t global_seed;
    uint32_t global_word;
    uint32_t layout_pointer;
    uint32_t shared_random;
    uint32_t board_frame_sp;
    uint32_t board_saved_ra;
    uint32_t stop_pc;
} T64VBoardCreatePrefixM471;
int t64v_original_board_create_prefix_m471(
    T64VOriginalSetupStateM468 *setup,
    T64VOriginalUpdateHandlerEntry *entry,
    T64VBoardCreatePrefixM471 *board);
#endif
