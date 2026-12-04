#ifndef T64V_BOARD_COMPLETE_INTERNAL_H
#define T64V_BOARD_COMPLETE_INTERNAL_H
#include "t64v_board_state_m493.h"
/* Internal, prevalidated staged records only. No publication on error. */
int t64v_rom_board_complete_internal(T64VRom *rom,
    const T64VOriginalSetupStateM468 *setup,const T64VOriginalUpdateHandlerEntry *entry,
    T64VBoardCreateSlotM472 *q,const T64VBoardCreateLayoutM474 *layout,
    unsigned i,uint32_t *event_word,T64VBoardStateM493 *r);
#endif
