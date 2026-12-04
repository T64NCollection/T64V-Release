#ifndef T64V_LATERAL_BRIDGE_H
#define T64V_LATERAL_BRIDGE_H

#include "t64v_rom_reader.h"
#include "../src/recovered/horizontal_move.h"
#include <stdint.h>

/*
 * ROM-first original board horizontal step:
 * original 0x800166CC input/repeat/movement + verified 0x80015CE0
 * placement collision using runtime owner-ROM-loaded 5x5 shapes.
 */
typedef struct {
    T64VHorizontalMoveState move;
    int16_t shape_group;       /* original board+0x348 */
    int16_t shape_variant;     /* original board+0x34C */
    int16_t shape_size_flag;   /* original board+0x34A */
    int16_t piece_y;           /* original board+0x35A */
    int16_t board_width;       /* original board+0x374 */
    int16_t board_height;      /* original board+0x376 */
    uint8_t alternate_tables; /* original board+0x2C4 */
    const uint8_t *occupied;   /* original board+0x378; stride 20 */
} T64VOriginalLateralStep;

/* ONE original-worker invocation only. No game Hz claims.
 * Errors on bad ROM/selector/width without partial state change.
 */
int t64v_lateral_step_from_rom(T64VRom *rom,T64VOriginalLateralStep *board);
#endif
