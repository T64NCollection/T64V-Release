#ifndef T64V_BOARD_CREATE_RETURN_M478_H
#define T64V_BOARD_CREATE_RETURN_M478_H
#include "board_create_slot_m472.h"
/* Consume completed M477 loop, restore the modeled scene pointer/SP
 * from original board frame, execute case0 completion stores and common
 * tail at 15558. Stop before the original 15580 JAL. The other saved
 * registers are outside this portable scene-state interface.
 * Prefix/slot are historical completion records, kept read-only. */
int t64v_original_board_create_return_m478(
    T64VOriginalSetupStateM468 *setup,T64VOriginalUpdateHandlerEntry *entry,
    const T64VBoardCreatePrefixM471 *prefix,const T64VBoardCreateSlotM472 *slot);
#endif
