#ifndef T64V_BOARD_CREATE_SLOT_M472_H
#define T64V_BOARD_CREATE_SLOT_M472_H
#include "board_create_prefix_m471.h"
#include "scoreboard_scene_start_m411.h"
/* One original board creation loop iteration, starting at 12AE4.
 * Caller supplies four live, nonaliased board records in pointer order.
 * Inactive iteration executes tail through 12DB0; active iteration stops
 * at 12B90 after actual M411 scoreboard setup, BEFORE progression.
 * Subsequent active-loop completion is not implemented here. */
typedef struct {
    uint8_t boards[4][T64V_MARKED_ROWS_BOARD_BYTES];
    uint32_t index,active_ordinal,stop_pc;
    uint32_t current_board,layout_record,scratch_record,inverse_seed;
} T64VBoardCreateSlotM472;
int t64v_original_board_create_slot_m472(
    const T64VOriginalSetupStateM468 *setup,
    const T64VOriginalUpdateHandlerEntry *entry,
    const T64VBoardCreatePrefixM471 *prefix,
    T64VBoardCreateSlotM472 *slot,
    const uint8_t *saved,size_t saved_bytes);
#endif
