#ifndef T64V_COLLISION5_H
#define T64V_COLLISION5_H
#include <stdint.h>
#include <stddef.h>

/*
 * Original Japanese Tetris 64 N64 ROM function VRAM 0x80015CE0.
 * Checks whether a 5x5 ROM-resident shape can occupy given playfield
 * coordinates, including one-cell or doubled-cell placement modes.
 *
 * The shape is always supplied separately: a future owner-ROM loader
 * will resolve original 0x8001578C pointer lookup. No ROM art included.
 *
 * Valid gameplay board dimensions are nonnegative and <= 20, grid
 * is a row-major 20-byte-stride occupancy view of the original
 * board+0x378 region. Caller guarantees occupancy holds >=height*20
 * bytes, shape is a nonempty 25-byte original pattern, and coordinates
 * keep any index range in allocated occupancy.
 *
 * IMPORTANT: the shape's +0x350 selector is for ROM shape LOOKUP, not
 * guaranteed to represent horizontal position. The actual candidate
 * playfield offset is board+0x358 + dx and board+0x35A + dy.
 */
typedef struct {
    int16_t shape_size_flag;  /* original board+0x34A: 0=single, else double */
    int16_t board_width;      /* original board+0x374 */
    int16_t board_height;     /* original board+0x376 */
    int16_t piece_x;         /* original board+0x358 */
    int16_t piece_y;         /* original board+0x35A */
    const uint8_t *occupied; /* original board+0x378, stride 20 */
} T64VCollisionBoard;

/*
 * For original inputs where all occupancy accesses are valid.
 * Returns 1 if placement fits original borders and empty board
 * cells, 0 if it intersects walls, floor, or occupied cells.
 */
int32_t t64v_can_place_shape5(const T64VCollisionBoard *board,
                              const uint8_t shape[25],
                              int32_t offset_x,int32_t offset_y);
#endif
