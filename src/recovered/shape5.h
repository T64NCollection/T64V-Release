#ifndef T64V_SHAPE5_H
#define T64V_SHAPE5_H
#include <stdint.h>

/*
 * A five-by-five byte pattern, exactly 25 bytes in row-major order.
 * Original Tetris 64 MIPS functions:
 *   0x8001585C: scan a column, stride 5
 *   0x800158B0: scan a row, contiguous 5 bytes
 *   0x8001590C: pack bounding rows and columns into a uint32
 *
 * Values only need be nonzero; original byte semantics are preserved.
 * Bounds arguments must lie in [0,4].
 */
uint32_t t64v_shape5_column_occupied(const uint8_t shape[25], uint32_t col);
uint32_t t64v_shape5_row_occupied(const uint8_t shape[25], uint32_t row);

/*
 * Precondition: at least one of the 25 cells is nonzero (the original
 * MIPS function never terminates when given an all-zero pattern).
 * Packing, from high to low bytes:
 *  first occupied row, last occupied row,
 *  first occupied column, last occupied column.
 */
uint32_t t64v_shape5_packed_bounds(const uint8_t shape[25]);
#endif
