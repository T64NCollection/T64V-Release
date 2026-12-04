#include "t64v_board_epilogue_rom.h"
#include "../src/recovered/board_worker_epilogue.h"

/* N64 0x80045A20 from original resident VRAM = ROM+0x7FFFF400.
 * Pure functional address: DO NOT embed original table values.
 */
#define T64V_ORIGINAL_EPILOGUE_TABLE_OFF UINT32_C(0x00046620)

int t64v_rom_board_worker_epilogue(
    T64VRom *rom,
    uint8_t board[T64V_MARKED_ROWS_BOARD_BYTES],
    uint32_t *global_event,
    uint8_t original_bio_valid,
    int16_t original_bio_value) {
    int16_t threshold=0;
    if(!rom || !board || !global_event)return T64V_ROM_ERR_PARAM;
    if(!rom->file || !rom->fully_verified)
        return T64V_ROM_ERR_REVISION;

    if(t64v_read_be16(board+0x2E6U)==2) {
        const int32_t timer=t64v_read_be16(board+0x2FCU);
        const int16_t after=(int16_t)(uint16_t)(uint32_t)(timer-1);
        if(after<=0) {
            uint8_t raw[2];
            const int32_t index=t64v_read_be16(board+0x2F6U);
            int rc;
            if(index<0 || index>5)return T64V_ROM_ERR_BOUND;
            rc=t64v_rom_read(rom,
                 T64V_ORIGINAL_EPILOGUE_TABLE_OFF+(uint32_t)index*2U,
                 raw,sizeof(raw));
            if(rc!=T64V_ROM_OK)return rc;
            threshold=(int16_t)((uint16_t)((uint16_t)raw[0]<<8)|
                                (uint16_t)raw[1]);
        }
    }
    if(t64v_original_board_worker_epilogue(
         board,global_event,threshold,
         original_bio_valid,original_bio_value)!=0)
        return T64V_ROM_ERR_PARAM;
    return T64V_ROM_OK;
}
