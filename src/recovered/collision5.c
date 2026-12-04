#include "collision5.h"
#include "shape5.h"

int32_t t64v_can_place_shape5(const T64VCollisionBoard *b,
                              const uint8_t shape[25],
                              int32_t dx,int32_t dy) {
    uint32_t packed;
    uint32_t min_col,max_col,max_row;
    int32_t x,y;
    int32_t scale;
    uint32_t row,col;

    packed=t64v_shape5_packed_bounds(shape);
    min_col=(packed>>8)&255U;
    max_col=packed&255U;
    max_row=(packed>>16)&255U;
    /* Original normal size chooses v1=0 / t1=1, otherwise v1=1 / t1=2.
     * 32-bit int arithmetic is sufficient for native valid board ranges.
     */
    scale=b->shape_size_flag!=0?2:1;
    x=(int32_t)b->piece_x+dx;
    y=(int32_t)b->piece_y+dy;
    if(x+(int32_t)min_col*scale<0) return 0;
    if(x+(int32_t)max_col*scale+(scale-1)>=b->board_width) return 0;
    if(y+(int32_t)max_row*scale+(scale-1)>=b->board_height) return 0;

    for(row=0;row<5;row++) {
        for(col=0;col<5;col++) {
            const int32_t board_x=x+(int32_t)col*scale;
            const int32_t board_y=y+(int32_t)row*scale;
            if(shape[row*5+col]==0) continue;
            /* Original permits pieces entirely/partially above the
             * playfield. For double cells whose top sample is above
             * zero it skips both rows of this cell.
             */
            if(board_y<0) continue;
            if(scale==1) {
                if(b->occupied[20*board_y+board_x]!=0) return 0;
            } else {
                const uint8_t *p=b->occupied+20*board_y+board_x;
                if(p[0] || p[1] || p[20] || p[21]) return 0;
            }
        }
    }
    return 1;
}
