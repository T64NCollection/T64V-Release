#include "line_blink.h"

static void apply_mask(uint8_t *board,uint32_t base,int32_t row,
                       uint32_t bits,int set) {
    uint8_t *dst=board+base+4U*(uint32_t)row;
    uint32_t old=t64v_read_be32(dst);
    t64v_write_be32(dst,set?(old|bits):(old&~bits));
}

void t64v_original_line_blink(
    uint8_t board[T64V_MARKED_ROWS_BOARD_BYTES]) {
    const int32_t timer=t64v_read_be16(board+0x340);
    const uint32_t phase=(uint32_t)(19-timer)&3U;
    const int set=phase==0;
    const int32_t width=t64v_read_be16(board+0x374);
    const int32_t height=t64v_read_be16(board+0x376);
    int32_t row;
    if(phase!=0 && phase!=2) return;
    for(row=0;row<height;row++) {
        int32_t x;
        if(board[0x8c8+(uint32_t)row]==0) continue;
        for(x=0;x<width;x++) {
            const uint8_t cell=board[0x378+(uint32_t)row*20U+(uint32_t)x];
            const uint32_t type=(uint32_t)cell&0x50U;
            const uint32_t bit=UINT32_C(1)<<((uint32_t)x&31U);
            apply_mask(board,0x1b4U,row,bit,set);
            if(type==0x10U) {
                apply_mask(board,0x1b8U,row,bit,set);
                if((cell&0x20U)==0U) {
                    const uint32_t next=UINT32_C(1)<<(((uint32_t)x+1U)&31U);
                    apply_mask(board,0x1b4U,row,next,set);
                    apply_mask(board,0x1b8U,row,next,set);
                    x++; /* Original loop advances over second 2x subcell. */
                }
            } else if(type==0x40U) {
                apply_mask(board,0x1b0U,row,bit,set);
                if((cell&0x80U)==0U) {
                    const uint32_t next=UINT32_C(1)<<(((uint32_t)x+1U)&31U);
                    apply_mask(board,0x1b4U,row,next,set);
                    apply_mask(board,0x1b0U,row,next,set);
                    x++;
                }
            }
        }
    }
}
