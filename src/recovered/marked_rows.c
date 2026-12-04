#include "marked_rows.h"
#include <string.h>

uint32_t t64v_read_be32(const uint8_t *p) {
    return ((uint32_t)p[0]<<24)|((uint32_t)p[1]<<16)|
           ((uint32_t)p[2]<<8)|(uint32_t)p[3];
}
int16_t t64v_read_be16(const uint8_t *p) {
    return (int16_t)(uint16_t)(((uint16_t)p[0]<<8)|p[1]);
}
void t64v_write_be32(uint8_t *p,uint32_t v) {
    p[0]=(uint8_t)(v>>24);p[1]=(uint8_t)(v>>16);
    p[2]=(uint8_t)(v>>8);p[3]=(uint8_t)v;
}
void t64v_write_be16(uint8_t *p,int16_t v) {
    uint16_t x=(uint16_t)v;
    p[0]=(uint8_t)(x>>8);p[1]=(uint8_t)x;
}
static void mark(uint8_t *board,uint32_t base,int32_t row,uint32_t bits) {
    uint8_t *dst=board+base+(uint32_t)row*4U;
    t64v_write_be32(dst,t64v_read_be32(dst)|bits);
}
void t64v_consume_original_marked_rows(
    uint8_t board[T64V_MARKED_ROWS_BOARD_BYTES],
    uint32_t original_table_value,
    uint32_t *event_word) {

    int32_t height=t64v_read_be16(board+0x376);
    int32_t width=t64v_read_be16(board+0x374);
    int32_t count=0;
    int32_t contains_large=0;
    int32_t row;
    memset(board+0x01c,0,0x88);
    memset(board+0x0a4,0,0x88);
    for(row=0;row<height;row++) {
        int32_t x;
        if(board[0x8c8+(uint32_t)row]==0) continue;
        count++;
        for(x=0;x<width;x++) {
            uint32_t first=(UINT32_C(1) << ((uint32_t)x&31U));
            uint8_t cell=board[0x378+(uint32_t)row*20U+(uint32_t)x];
            uint32_t type=(uint32_t)cell&0x50U;
            mark(board,0x23c,row,first);
            if(type==0x10U) {
                contains_large=1;
                mark(board,0x01c,row,first);
                mark(board,0x240,row,first);
                mark(board,0x020,row,first);
                if((cell&0x20U)==0) {
                    uint32_t next=UINT32_C(1)<<(((uint32_t)x+1U)&31U);
                    mark(board,0x0a4,row,first);
                    mark(board,0x0a8,row,first);
                    mark(board,0x23c,row,next);
                    mark(board,0x01c,row,next);
                    mark(board,0x240,row,next);
                    mark(board,0x020,row,next);
                    mark(board,0x0a4,row,next);
                    mark(board,0x0a8,row,next);
                    /* Original ADDIU a0/a2 in subtype branch, THEN
                     * common loop increment: skip paired neighbor.
                     */
                    x++;
                }
            } else if(type==0x40U) {
                contains_large=1;
                mark(board,0x01c,row,first);
                mark(board,0x238,row,first);
                mark(board,0x018,row,first);
                if((cell&0x80U)==0) {
                    uint32_t next=UINT32_C(1)<<(((uint32_t)x+1U)&31U);
                    mark(board,0x0a4,row,first);
                    mark(board,0x0a0,row,first);
                    mark(board,0x23c,row,next);
                    mark(board,0x01c,row,next);
                    mark(board,0x238,row,next);
                    mark(board,0x018,row,next);
                    mark(board,0x0a4,row,next);
                    mark(board,0x0a0,row,next);
                    x++;
                }
            }
        }
    }
    t64v_write_be16(board+0x340,30);
    t64v_write_be16(board+0x344,(int16_t)contains_large);
    t64v_write_be16(board+0x338,(int16_t)(uint16_t)(
        (uint32_t)(int32_t)t64v_read_be16(board+0x338)+(uint32_t)count));
    t64v_write_be16(board+0x33c,(int16_t)count);
    if(count<4) *event_word|=8U;
    else *event_word|=16U;
    if(t64v_read_be16(board+0x346)!=0) {
        uint32_t value=t64v_read_be32(board+0x2dc);
        t64v_write_be32(board+0x2dc,value*((uint32_t)count+1U));
    } else {
        t64v_write_be32(board+0x2dc,original_table_value);
    }
    t64v_write_be16(board+0x346,(int16_t)(uint16_t)(
        (uint32_t)(int32_t)t64v_read_be16(board+0x346)+1U));
}
