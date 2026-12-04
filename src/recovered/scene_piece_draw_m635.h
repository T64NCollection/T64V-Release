#ifndef T64V_SCENE_PIECE_DRAW_M635_H
#define T64V_SCENE_PIECE_DRAW_M635_H
#include "scene_rect_clip_m633.h"
typedef struct {
    uint32_t words[150],word_count,next_cursor,visible_cells;
} T64VPieceDrawM635;
/* Source 194B8..195E0: render original 5x5 shape using nonzero cell
 * membership, ordinary/large spacing and actual clipped rectangles. */
int t64v_piece_draw_m635(uint32_t,const T64VClipRectM633 *,int16_t,const uint8_t [25],int16_t,int16_t,T64VPieceDrawM635 *);
#endif
