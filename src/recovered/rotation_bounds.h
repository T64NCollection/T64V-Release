#ifndef T64V_ROTATION_BOUNDS_H
#define T64V_ROTATION_BOUNDS_H
#include <stdint.h>

/*
 * Original N64 0x80015F0C..0x80015FE4: a horizontal-fit
 * predicate for a candidate 5x5 shape, DISTINCT from full grid
 * collision 0x80015CE0. The original function examines only
 * occupied pattern column bounds and board left/right edges.
 *
 * Caller provides original 25-byte ROM shape already retrieved
 * via 0x8001578C, not original ROM shape bytes in source.
 */
int32_t t64v_rotation_fits_width(const uint8_t shape[25],
                                 int16_t size_flag,int16_t board_width,
                                 int16_t piece_x,int32_t offset_x);
#endif
