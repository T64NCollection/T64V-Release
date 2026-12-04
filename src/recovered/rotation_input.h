#ifndef T64V_ROTATION_INPUT_H
#define T64V_ROTATION_INPUT_H
#include <stdint.h>

/*
 * Original Japanese Tetris 64 N64 0x800162EC..0x80016324:
 * compute the raw signed shape-selector rotation delta.
 *
 * Board+0x322 is a 16-bit rotation input bitmask, where
 * 0x4000 contributes +2 and 0x8000 contributes -2.
 * Board+0x2CB reverses the signed result when nonzero.
 * Simultaneous pressed directions cancel; no input returns 0.
 *
 * This does not implement wall kicks, rotation placement or
 * display-orientation smoothing; original 0x80016540 follows.
 */
int32_t t64v_rotation_input_delta(uint16_t rotation_bits,
                                   uint8_t reverse_rotation);
#endif
