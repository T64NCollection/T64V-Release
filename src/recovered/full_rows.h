#ifndef T64V_FULL_ROWS_H
#define T64V_FULL_ROWS_H
#include <stdint.h>

/* Original Japanese Tetris 64 N64 0x80016C8C..0x80016CFC.
 * Checks original board +0x378 occupancy bytes (row-major stride20)
 * from start_row inclusive to end_row exclusive. Each fully occupied
 * row sets board+0x8C8[ row ]=1 and returns 1 if any were marked.
 *
 * The original does NOT clear preexisting marks for nonfull rows.
 * All array access bounds must be validated by the native caller
 * before invoking this original unchecked routine.
 */
typedef struct {
    int16_t width;             /* board+0x374 */
    const uint8_t *occupied;   /* board+0x378, 20-byte row stride */
    uint8_t *row_marks;        /* board+0x8C8, one byte per row */
} T64VFullRowScanner;
int32_t t64v_mark_full_rows(const T64VFullRowScanner *board,
                            int32_t start_row,int32_t end_row);
#endif
