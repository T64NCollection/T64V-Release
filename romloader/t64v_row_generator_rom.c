#include "t64v_row_generator_rom.h"
#include "../src/recovered/board_row_generator.h"

/* Source original N64 resident VRAM=ownerROM+0x7FFFF400.
 * Table original N64 0x800459C4 = owner-ROM 0x465C4.
 * This is a machine-code address, NOT game asset data.
 */
#define ORIGINAL_ROW_COLOR_TABLE_OFF UINT32_C(0x000465C4)

int t64v_rom_generate_board_row(
    T64VRom *rom,uint8_t board[T64V_MARKED_ROWS_BOARD_BYTES],
    int32_t row) {
    int32_t width,height,player;
    uint8_t original_rom_byte=0;
    int rc;
    if(!rom || !board)return T64V_ROM_ERR_PARAM;
    if(!rom->file || !rom->fully_verified)
        return T64V_ROM_ERR_REVISION;
    width=t64v_read_be16(board+0x374U);
    height=t64v_read_be16(board+0x376U);
    player=t64v_read_be16(board+0x312U);
    if(width<7 || width>20 || height<1 || height>T64V_ROW_GENERATOR_MAX_HEIGHT ||
       row<0 || row>=height || player<0 || player>3)
        return T64V_ROM_ERR_BOUND;
    rc=t64v_rom_read(rom,ORIGINAL_ROW_COLOR_TABLE_OFF+(uint32_t)player,
                     &original_rom_byte,1);
    if(rc!=T64V_ROM_OK)return rc;
    if(t64v_original_generate_board_row(
        board,row,original_rom_byte)!=0)return T64V_ROM_ERR_BOUND;
    return T64V_ROM_OK;
}
