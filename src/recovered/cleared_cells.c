#include "cleared_cells.h"
#include <string.h>

void t64v_original_clear_marked_cells(
    uint8_t board[T64V_MARKED_ROWS_BOARD_BYTES]) {
    const int32_t height=t64v_read_be16(board+0x376);
    const int32_t width=t64v_read_be16(board+0x374);
    int32_t row;
    memset(board+0x1b4,0,(size_t)height*4U);
    memset(board+0x23c,0,(size_t)height*4U);
    for(row=0;row<height;row++) {
        int32_t col;
        if(board[0x8c8+(uint32_t)row]==0)continue;
        for(col=0;col<width;col++) {
            const uint32_t pos=0x378U+(uint32_t)row*20U+(uint32_t)col;
            const uint8_t original=board[pos];
            const uint32_t type=(uint32_t)original&0x50U;
            const uint32_t mask=t64v_read_be32(
                board+0xa4U+(uint32_t)row*4U);
            const uint32_t bit=UINT32_C(1)<<((uint32_t)col&31U);
            if(type==0x10U) {
                if((mask&bit)==0U) {
                    board[pos]=0;
                    board[pos+20U]=0;
                } else {
                    const uint8_t upper=(uint8_t)((original&15U)|0x30U);
                    const uint8_t lower=(uint8_t)((original&15U)|0xC0U);
                    board[pos]=upper;
                    board[pos+20U]=lower;
                    col++;
                    board[pos+1U]=upper;
                    board[pos+21U]=lower;
                }
            } else if(type==0x40U) {
                if((mask&bit)==0U) {
                    board[pos]=0;
                    board[pos-20U]=0;
                } else {
                    const uint8_t lower=(uint8_t)((original&15U)|0xC0U);
                    const uint8_t upper=(uint8_t)((original&15U)|0x30U);
                    board[pos]=lower;
                    board[pos-20U]=upper;
                    col++;
                    board[pos+1U]=lower;
                    board[pos-19U]=upper;
                }
            } else {
                board[pos]=0;
            }
        }
    }
}
