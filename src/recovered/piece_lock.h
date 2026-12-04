#ifndef T64V_PIECE_LOCK_H
#define T64V_PIECE_LOCK_H
#include <stdint.h>

/*
 * Native C reconstruction of original Japanese Tetris 64 N64 MIPS
 * VRAM 0x80015FE8..0x800161D8.
 *
 * Original board relative fields:
 * +0x34A signed halfword shape_size (zero=one cell per shape bit,
 * otherwise 2x2 cells);
 * +0x34E signed halfword piece value, stored as value+1 in cells;
 * +0x358/+0x35A signed halfwords x/y position.
 * Original grid begins board+0x378 with 20-byte row stride.
 *
 * Original ROM shape pointer is resolved externally and passed as
 * 25 bytes row-major. Values that are nonzero represent occupied.
 * Caller MUST validate placement with original collision routine,
 * and guarantee all written 20-stride grid offsets are in bounds.
 * The original writer assumes a legal location and does not check it.
 */
typedef struct {
    int16_t shape_size;
    int16_t piece_value;
    int16_t piece_x;
    int16_t piece_y;
} T64VLockPiece;

/*
 * Every original occupied cell is stored as piece_value+1.
 * For 2x2 mode, four pieces each store that value OR respectively
 * 0x10, 0x20, 0x40, 0x80, preserving the original larger-cell
 * orientation encoding.
 */
void t64v_lock_piece(const T64VLockPiece *piece,
                     const uint8_t shape[25], uint8_t *grid);
#endif
