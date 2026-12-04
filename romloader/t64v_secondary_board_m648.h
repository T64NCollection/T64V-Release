#ifndef T64V_SECONDARY_BOARD_M648_H
#define T64V_SECONDARY_BOARD_M648_H
#include "t64v_boot_tables_m617.h"

typedef struct {
    int16_t x, y;
    unsigned count;
    uint8_t tiles[4][16];
} T64VSecondaryFrameM648;
typedef struct { T64VSecondaryFrameM648 frames[26]; } T64VSecondaryAssetsM648;
typedef struct {
    uint32_t words[114], word_count, next_cursor;
} T64VSecondaryDrawM648;

/* Load the original placement records once. The draw takes the M617
 * resident texture metadata and the three lists from the final Context A atlas. */
int t64v_secondary_assets_m648(T64VRom *, T64VSecondaryAssetsM648 *);
int t64v_secondary_board_m648(const uint8_t *board, size_t board_size,
                             const T64VSecondaryAssetsM648 *, const T64VBootTablesM617 *,
                             const uint32_t atlas_lists[3], uint32_t cursor, T64VSecondaryDrawM648 *);
#endif
