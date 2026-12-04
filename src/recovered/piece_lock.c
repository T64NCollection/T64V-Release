#include "piece_lock.h"

void t64v_lock_piece(const T64VLockPiece *piece,
                     const uint8_t shape[25], uint8_t *grid) {
    const int size=piece->shape_size!=0?2:1;
    /* The original MIPS builds an int32 from signed halfword +1,
     * then SB takes the bottom byte; OR mask happens before SB.
     */
    const uint8_t value=(uint8_t)((uint32_t)(int32_t)piece->piece_value+1U);
    int row,col;
    for(row=0;row<5;row++) {
        for(col=0;col<5;col++) {
            const int by=(int)piece->piece_y+row*size;
            const int bx=(int)piece->piece_x+col*size;
            uint8_t *cell;
            if(!shape[row*5+col]) continue;
            cell=grid+by*20+bx;
            if(size==1) {
                cell[0]=value;
            } else {
                cell[0]=(uint8_t)(value|0x10U);
                cell[1]=(uint8_t)(value|0x20U);
                cell[20]=(uint8_t)(value|0x40U);
                cell[21]=(uint8_t)(value|0x80U);
            }
        }
    }
}
