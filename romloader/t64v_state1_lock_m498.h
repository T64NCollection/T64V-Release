#ifndef T64V_STATE1_LOCK_M498_H
#define T64V_STATE1_LOCK_M498_H
#include "t64v_board_state_m493.h"
/* Internal staged state1 body, before common epilogue. Board must
 * be the validated active slot, with zero pending rotation offset. */
int t64v_rom_state1_lock_m498(T64VRom *rom,uint8_t *board,
    const uint8_t *descriptor,uint8_t global_invert,uint32_t *event);
#endif
