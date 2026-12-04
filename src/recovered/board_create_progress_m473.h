#ifndef T64V_BOARD_CREATE_PROGRESS_M473_H
#define T64V_BOARD_CREATE_PROGRESS_M473_H
#include "board_create_slot_m472.h"
/* Original 15624 progression, 15778 four-halfword reset, caller stores
 * at 12BA0/12BA4. Stop BEFORE original scratch helper JAL12BA8.
 * Full original in-bounds scene RAM required; no guessed game data.
 * Standalone helper supports all source modes, including default branch. */
int t64v_original_board_progress_m473(uint8_t *board,size_t board_bytes,
    const uint8_t *scene,size_t scene_bytes);
int t64v_original_board_create_progress_m473(
    const T64VOriginalSetupStateM468 *setup,
    T64VBoardCreateSlotM472 *slot);
/* Original 14578 after 1445C has selected a physical board. Update
 * its B-Type level and height in the decoded scene. */
int t64v_original_objective_progress_m522(uint8_t *scene, size_t scene_bytes,
    const uint8_t *board, size_t board_bytes);
#endif
