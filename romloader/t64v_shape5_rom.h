#ifndef T64V_SHAPE5_ROM_H
#define T64V_SHAPE5_ROM_H

#include "t64v_rom_reader.h"
#include <stdint.h>

/*
 * Recover original 5x5 pattern by following original Tetris 64 pointer
 * tables from owner ROM at virtual N64 RAM 0x80045890.
 *
 * Original MIPS pointer resolver: VRAM 0x8001578C.
 * group = board+0x348 (original small numeric shape-group selector);
 * variant = board+0x34C (within that group);
 * orientation_selector = original argument to resolver (from board+0x350).
 * BOTH table paths use (orientation_selector >> 1) & 3 for rotations
 * because the original MIPS branch delay slot sets a3 in both cases;
 * alternate_tables = original board+0x2C4 flag.
 *
 * The returned shape data remains in caller memory and MUST NOT be
 * embedded into executable resources or committed to the project.
 * Only call on full-SHA256-verified owner ROM from t64v_rom_open().
 *
 * Reject invalid (non-gameplay) selector combinations instead of
 * following arbitrary N64 pointers into unrelated code or data.
 */
int t64v_rom_shape5_load(T64VRom *rom, int16_t group,
                         int16_t variant, int32_t orientation_selector,
                         uint8_t alternate_tables, uint8_t output[25]);
#endif
