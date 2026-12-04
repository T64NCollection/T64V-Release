#ifndef T64V_BOARD_DISPATCH_ROM_H
#define T64V_BOARD_DISPATCH_ROM_H
#include "t64v_rom_reader.h"
#include <stdint.h>

/*
 * Original owner-ROM-backed board worker state jump table:
 * original N64 source 0x8001348C..0x800134A8 reads nine
 * original BE32 code pointers at original 0x8004AFD0.
 *
 * No original game data or table contents embedded in source.
 * The caller must supply FULL SHA256-verified supported
 * user-owned Tetris64 ROM. This resolves original source
 * targets (VRAM addresses) but does not execute original
 * code, an emulator, or claim full game-worker fidelity.
 */
#define T64V_ORIGINAL_BOARD_STATE_COUNT 9U
int t64v_rom_board_state_target(
    T64VRom *rom,int32_t signed_state,uint32_t *target_vram);
#endif
