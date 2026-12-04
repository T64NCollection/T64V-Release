#ifndef T64V_BOARD_SELECTOR3_M492_H
#define T64V_BOARD_SELECTOR3_M492_H
#include "t64v_board_next_worker_m485.h"
/* Actual selector3 prefix, first active board dispatch or pause branch.
 * Later boards must wait for the first callback's real return. */
typedef struct {
    uint32_t stop_pc,branch,saved_flags,active_index;
    uint32_t sp,ra,s0,s1,a0,v0,f12_bits;
} T64VBoardSelector3M492;
int t64v_rom_board_selector3_m492(T64VRom *rom,
    T64VOriginalSetupStateM468 *setup,T64VOriginalUpdateHandlerEntry *entry,
    T64VBoardCreateSlotM472 *slot,const T64VBoardNextWorkerM485 *worker,
    T64VBoardSelector3M492 *out);
int t64v_rom_board_result_begin_m507(T64VRom *rom,T64VOriginalSetupStateM468 *setup,
    T64VOriginalUpdateHandlerEntry *entry,T64VBoardCreateSlotM472 *slot,
    const T64VBoardNextWorkerM485 *worker,T64VBoardSelector3M492 *out);
#endif
