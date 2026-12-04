#ifndef T64V_BOARD_RNG_H
#define T64V_BOARD_RNG_H
#include <stdint.h>

/*
 * Two distinct LCGs operating on seeds embedded in per-board structs.
 * Original Japanese Tetris 64 resident N64 ROM:
 *   A: VRAM 0x80015804..0x8001582C, board+0x14
 *   B: VRAM 0x80015830..0x80015858, board+0x18
 *
 * Caller passes address of the appropriate original 32-bit seed.
 * Each function returns bits 31..16 of new seed after uint32 wrap.
 */
uint16_t t64v_board_rng_a(uint32_t *seed);
uint16_t t64v_board_rng_b(uint32_t *seed);

/*
 * Board creation routines 0x80012A34 and 0x80012DE4 call the global
 * ROM RNG once and assign one per-board seed and its bitwise inverse.
 * That seed pair is reused for each enabled board in the corresponding
 * original setup loop; it is not freshly randomized per player there.
 */
void t64v_board_seed_rng_pair(uint16_t global_random,
                              uint32_t *seed_a,
                              uint32_t *seed_b);
#endif
