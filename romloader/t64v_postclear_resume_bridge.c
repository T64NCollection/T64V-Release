#include "t64v_postclear_resume_bridge.h"
#include "t64v_marked_rows_rom.h"
#include "../src/recovered/full_rows.h"

int t64v_postclear_resume_from_rom(
    T64VRom *rom,uint8_t board[T64V_MARKED_ROWS_BOARD_BYTES],
    uint32_t *event_word,int32_t animation_active,
    uint32_t animation_completed) {
    int32_t width,height;
    if(!rom || !board || !event_word)
        return T64V_ROM_ERR_PARAM;
    if(!rom->fully_verified || !rom->file)
        return T64V_ROM_ERR_REVISION;
    width=t64v_read_be16(board+0x374U);
    height=t64v_read_be16(board+0x376U);
    if(width<0 || width>20 || height<0 || height>32)
        return T64V_ROM_ERR_PARAM;
    if(animation_active==0) {
        t64v_write_be16(board+0x31AU,4);
        if(t64v_read_be16(board+0x344U)!=0) {
            T64VFullRowScanner rows={0};
            int32_t found;
            rows.width=(int16_t)width;
            rows.occupied=board+0x378U;
            rows.row_marks=board+0x8C8U;
            found=t64v_mark_full_rows(&rows,0,height);
            if(found!=0) {
                int rc=t64v_marked_rows_from_rom(
                    rom,board,T64V_MARKED_ROWS_BOARD_BYTES,event_word);
                if(rc!=T64V_ROM_OK)return rc;
                t64v_write_be16(board+0x340U,20);
                t64v_write_be16(board+0x31AU,2);
            }
        }
    }
    if(animation_completed!=0)
        *event_word|=UINT32_C(0x00000004);
    return T64V_ROM_OK;
}
