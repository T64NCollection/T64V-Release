#include "postclear_animation.h"
int32_t t64v_original_postclear_animation(
    uint8_t board[T64V_MARKED_ROWS_BOARD_BYTES],
    uint32_t *completed_out) {
    int32_t row;
    int32_t any_active=0;
    uint32_t completed=0;
    int32_t height=t64v_read_be16(board+0x376);
    int32_t width=t64v_read_be16(board+0x374);
    for(row=0;row<height;row++) {
        int32_t col;
        for(col=0;col<width;col++) {
            uint8_t *value=board+0x620U+(uint32_t)(row*20+col);
            if(*value!=0) {
                *value=(uint8_t)((unsigned)*value-8U);
                any_active=1;
                if(*value==0)completed|=1U;
            }
        }
    }
    *completed_out=completed;
    return any_active;
}
