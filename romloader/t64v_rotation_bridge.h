#ifndef T64V_ROTATION_BRIDGE_H
#define T64V_ROTATION_BRIDGE_H
#include "t64v_rom_reader.h"
#include <stdint.h>

/* Original N64 VRAM 0x80016328 and 0x80016434 kick probes,
 * with the correct original collision or horizontal fit predicate,
 * using original user-ROM 25-byte 5x5 shapes.
 */
typedef struct {
    int16_t group;             /* board+0x348 */
    int16_t variant;           /* board+0x34C */
    int16_t shape_size_flag;   /* board+0x34A */
    int16_t piece_x;           /* board+0x358 */
    int16_t piece_y;           /* board+0x35A */
    int16_t board_width;       /* board+0x374 */
    int16_t board_height;      /* board+0x376 */
    uint8_t alternate_tables; /* board+0x2C4 */
    uint8_t allow_kicks;       /* board+0x2C9 */
    const uint8_t *occupied;   /* board+0x378, row stride 20 */
} T64VOriginalRotation;

/*
 * Candidate selector is unmodified orientation a1 from original
 * caller, usually old logical orientation plus +/-2.
 * use_boundary_only: original 0x80016434 instead of 0x80016328.
 * On invalid ROM/shape input return ROM error and leave offset
 * unchanged. On valid test return ROM_OK and success=0 or 1.
 * On unsuccessful search do NOT modify offset (original behavior).
 */
int t64v_original_rotation_try(T64VRom *rom,
                               const T64VOriginalRotation *board,
                               int32_t candidate_selector,
                               int use_boundary_only,
                               int32_t *offset,
                               int32_t *success);
#endif
