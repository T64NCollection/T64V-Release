#ifndef T64V_GAME_LISTS_M636_H
#define T64V_GAME_LISTS_M636_H
#include "t64v_cold_graphics_m623.h"
#include "../recovered/scene_board_grid_m634.h"
typedef struct {
    T64VGridListsM634 grid;
    uint32_t active[22],preview[22];
} T64VGameListsM636;
/* Real worker resource pair publication, not synthetic texture pointers.
 * Unmapped slots zero, since source tables overlap and end at 44 words. */
int t64v_game_lists_m636(const T64VColdGraphicsM623 *,T64VGameListsM636 *);
#endif
