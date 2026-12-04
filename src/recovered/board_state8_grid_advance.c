#include "board_state8_grid_advance.h"

int t64v_original_state8_grid_advance(
    uint8_t board[T64V_MARKED_ROWS_BOARD_BYTES]) {
    int32_t cursor,width,height;
    if(!board)return -1;
    cursor=t64v_read_be16(board+0x328U);
    if(cursor<0)return 0; /* N64 0x178E0 BLTZ source return. */
    width=t64v_read_be16(board+0x374U);
    height=t64v_read_be16(board+0x376U);
    /* Preserve source for real board geometry, refuse an
     * invalid synthetic board before ANY mutation.
     */
    if(width<=0 || width>20 || height<0 || height>32)
        return -1;

    for(;;) {
        int32_t row,col;
        uint8_t cell;
        uint32_t bit,first,second,offset;

        cursor=t64v_read_be16(board+0x328U);
        if(cursor<0)return 0;
        /* Original MIPS signed DIV/MFLO/MFHI.
         * With cursor>=0,width>0 both match C / and %.
         */
        row=cursor/width;
        col=cursor%width;
        if(row>=height) {
            t64v_write_be16(board+0x328U,-1);
            return 0;
        }
        /* Original grid row stride is 20 independent of
         * board width. Original masks use 4-byte row stride.
         */
        cell=board[0x378U+(uint32_t)row*20U+(uint32_t)col];
        if((cell&UINT8_C(0x0F))==0U) {
            t64v_write_be16(board+0x328U,
                            (int16_t)(uint16_t)(cursor+1));
            continue;
        }

        offset=(uint32_t)row*4U;
        first=t64v_read_be32(board+0x12CU+offset);
        bit=UINT32_C(1)<<((uint32_t)col&31U);
        if((first&bit)!=0U) {
            t64v_write_be16(board+0x328U,
                            (int16_t)(uint16_t)(cursor+1));
            continue;
        }

        first|=bit;
        t64v_write_be32(board+0x12CU+offset,first);
        if((cell&UINT8_C(0x10))!=0U) {
            second=t64v_read_be32(board+0x130U+offset)|bit;
            t64v_write_be32(board+0x130U+offset,second);
            if((cell&UINT8_C(0x20))==0U) {
                bit=UINT32_C(1)<<(((uint32_t)col+1U)&31U);
                t64v_write_be32(board+0x12CU+offset,first|bit);
                t64v_write_be32(board+0x130U+offset,second|bit);
            }
        }
        t64v_write_be16(board+0x328U,
                        (int16_t)(uint16_t)(cursor+1));
        return 0;
    }
}
