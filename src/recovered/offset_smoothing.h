#ifndef T64V_OFFSET_SMOOTHING_H
#define T64V_OFFSET_SMOOTHING_H
#include <stdint.h>

/*
 * Original Tetris 64 MIPS routine 0x800168C0..0x80016904:
 * board+0x354 holds an outstanding signed adjustment.
 * board+0x352 holds the offset accumulated from that adjustment.
 * On each ORIGINAL update, applies at most two signed units.
 * Does not determine Vita display frame rate or player controls.
 */
void t64v_offset_smooth(int16_t *pending_delta,
                            int16_t *smoothed_position);
#endif
