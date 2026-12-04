#ifndef T64V_ENTRY_DELAY_M499_H
#define T64V_ENTRY_DELAY_M499_H
#include "t64v_board_state_m493.h"
/* Staged state4/6/7 bodies. No epilogue; caller owns rollback. */
int t64v_rom_entry_delay_m499(T64VRom *rom,uint8_t *board,int16_t players,
    int16_t predicate_scene,uint16_t *mask,uint32_t *event);
#endif
