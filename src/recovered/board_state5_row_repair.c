#include "board_state5_row_repair.h"

int t64v_original_state5_row_repair(
    uint8_t board[T64V_MARKED_ROWS_BOARD_BYTES],int32_t original_shift,
    T64VOriginalRowGenerator generator,void *opaque) {
    int32_t height,width,remaining,row;
    if(!board)return -1;
    height=t64v_read_be16(board+0x376U);
    width=t64v_read_be16(board+0x374U);
    if(width<=0 || width>20 || height<0 || height>32 ||
       original_shift<0 || original_shift>height ||
       (original_shift>0 && !generator))return -1;

    remaining=height-original_shift;
    /* Source original N64 0x80017B90 JAL 0x80027D10
     * copies each byte FORWARD. Never replace with
     * memmove: when width>10 the source 2*width byte
     * copy regions can overlap adjacent board rows.
     */
    for(row=0;row<remaining;row++) {
        uint32_t dst=0x378U+(uint32_t)row*20U;
        uint32_t src=0x378U+(uint32_t)(row+original_shift)*20U;
        uint32_t n;
        for(n=0;n<(uint32_t)width*2U;n++)
            board[dst+n]=board[src+n];
    }
    /* Source original N64 0x80017BC8 JAL 0x800179E8
     * generator invoked exactly once for each trailing
     * row and in increasing row order.
     */
    for(row=remaining;row<height;row++)
        generator(opaque,board,row);
    return original_shift;
}
