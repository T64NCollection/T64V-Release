#include "t64v_marked_rows_rom.h"

int t64v_marked_rows_from_rom(T64VRom *rom,uint8_t *board,
                              size_t size,uint32_t *event_word) {
    int32_t width,height;
    uint32_t lines=0;
    uint32_t table_value=0;
    int rc;
    uint32_t row;
    uint8_t original_be[4];
    if(!rom || !board || !event_word)return T64V_ROM_ERR_PARAM;
    if(!rom->fully_verified || !rom->file)return T64V_ROM_ERR_REVISION;
    if(size<T64V_MARKED_ROWS_BOARD_BYTES)return T64V_ROM_ERR_PARAM;
    width=t64v_read_be16(board+0x374);
    height=t64v_read_be16(board+0x376);
    if(width<0 || width>20 || height<0 || height>32)
        return T64V_ROM_ERR_PARAM;
    for(row=0;row<(uint32_t)height;row++) {
        if(board[0x8c8+row]!=0)lines++;
    }
    if(t64v_read_be16(board+0x346)==0) {
        /* Original N64 resident VRAM 0x800459A0; resident bias
         * 0x7FFFF400 so canonical owner ROM offset 0x465A0.
         */
        uint32_t offset=UINT32_C(0x465A0)+lines*4U;
        rc=t64v_rom_read(rom,offset,original_be,4);
        if(rc!=T64V_ROM_OK)return rc;
        table_value=t64v_read_be32(original_be);
    }
    t64v_consume_original_marked_rows(board,table_value,event_word);
    return T64V_ROM_OK;
}
