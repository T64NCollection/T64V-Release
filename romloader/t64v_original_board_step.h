#ifndef T64V_ORIGINAL_BOARD_STEP_H
#define T64V_ORIGINAL_BOARD_STEP_H

#include "t64v_rom_reader.h"
#include "../src/recovered/gravity_tick.h"
#include <stdint.h>

/* Native ROM-first bridge for the already-verified original gravity
 * and shape collision routines. All shape data comes from caller ROM.
 * No assumptions about frame cadence, rendering or input mapping.
 */
typedef struct {
    T64VGravityState gravity;
    int16_t shape_group;        /* N64 board+0x348 */
    int16_t shape_variant;      /* N64 board+0x34C */
    int16_t shape_size_flag;    /* N64 board+0x34A, zero=1x else=2x */
    int16_t piece_x;            /* N64 board+0x358 */
    int16_t board_width;        /* N64 board+0x374 */
    int16_t board_height;       /* N64 board+0x376 */
    uint8_t alternate_tables;  /* N64 board+0x2C4 */
    const uint8_t *occupied;    /* N64 board+0x378, row stride 20 */
} T64VOriginalBoardStep;

/*
 * Advance exactly ONE original game's gravity invocation.
 * Requires an open fully verified owner ROM. Returns ROM error
 * if pattern loading fails and DOES NOT mutate state on failure.
 * Call only with dimensions <=20, height<=buffer allocated rows,
 * and a valid nonempty occupancy buffer.
 */
int t64v_original_board_step(T64VRom *rom, T64VOriginalBoardStep *board);
#endif
