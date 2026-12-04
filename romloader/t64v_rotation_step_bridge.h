#ifndef T64V_ROTATION_STEP_BRIDGE_H
#define T64V_ROTATION_STEP_BRIDGE_H
#include "t64v_rom_reader.h"
#include "../src/recovered/rotation_step.h"
#include <stdint.h>

/*
 * Entire original per-board rotation update at N64 0x80016540,
 * composed with original-ROM shape lookup, original kick tests
 * 0x80016328/0x80016434, collision/boundary and 0x800161DC
 * active y-only spawn adjustment.
 *
 * use_boundary_only matches original a1 flag, NOT a new game rule.
 */
typedef struct {
    T64VRotationStepState step;
    int16_t group;             /* board+0x348 */
    int16_t variant;           /* board+0x34C */
    int16_t shape_size_flag;   /* board+0x34A */
    int16_t board_width;       /* board+0x374 */
    int16_t board_height;      /* board+0x376 */
    uint8_t alternate_tables; /* board+0x2C4 */
    uint8_t allow_kicks;       /* board+0x2C9 */
    uint8_t special_height;    /* board+0x2C5 */
    const uint8_t *occupied;   /* board+0x378, stride 20 */
} T64VOriginalRotationFrame;

/*
 * Advance one original-worker rotation update.
 * Never commit partial state changes when original ROM lookup
 * or shape positioning fails.
 */
int t64v_rotation_step_from_rom(T64VRom *rom,
                                T64VOriginalRotationFrame *frame,
                                int use_boundary_only);
#endif
