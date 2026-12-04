#ifndef T64V_BOARD_CREATE_FINISH_M479_H
#define T64V_BOARD_CREATE_FINISH_M479_H
#include "t64v_board_create_loop_m477.h"
/* Last original UPDATE helper and parent return after case zero.
 * The caller provides the current mutable global word 800DD554.
 * Seed is taken from the completed M471 prefix; output seed reflects
 * the optional original additional RNG draw. Stops at handler 80020120.
 * Board records and prefix remain historical read-only inputs. */
typedef struct {
    uint32_t global_800dd554,global_seed;
    uint32_t return_v0,return_ra,return_s0,return_sp;
    uint32_t branch; /* 1 selected equal,2 selected unequal,3 average equal,4 average unequal */
} T64VBoardCreateFinishM479;
int t64v_rom_board_create_finish_m479(T64VRom *rom,
    T64VOriginalSetupStateM468 *setup,T64VOriginalUpdateHandlerEntry *entry,
    const T64VBoardCreatePrefixM471 *prefix,const T64VBoardCreateSlotM472 *slot,
    T64VBoardCreateFinishM479 *result);
/* Later selector2 no-confirm common tail. The result carries current
 * seed and global word from previous completed UPDATE; no reseed. */
int t64v_rom_board_wait_finish_m488(T64VRom *rom,
    T64VOriginalSetupStateM468 *setup,T64VOriginalUpdateHandlerEntry *entry,
    const T64VBoardCreateSlotM472 *slot,T64VBoardCreateFinishM479 *result);
#endif
