#include "t64v_board_prelude_rom.h"
#include "t64v_board_dispatch_rom.h"
#include "../src/recovered/board_pre_dispatch.h"

#define ORIGINAL_BOARD_WORKER_EXIT UINT32_C(0x80013A18)

int t64v_rom_board_pre_dispatch(
    T64VRom *rom,uint8_t board[T64V_MARKED_ROWS_BOARD_BYTES],
    int16_t original_global_mode,uint32_t *global_event_word,
    uint32_t *target_vram) {
    int16_t state;
    int rc;
    if(!rom || !board || !global_event_word || !target_vram)
        return T64V_ROM_ERR_PARAM;
    if(!rom->file || !rom->fully_verified)
        return T64V_ROM_ERR_REVISION;
    /* The ROM table is opened only after exact full SHA256 owner
     * verification; invalid states are a normal ORIGINAL MIPS
     * epilogue path, not an error or an unsafe pointer read.
     */
    state=t64v_original_board_pre_dispatch(
        board,original_global_mode,global_event_word);
    rc=t64v_rom_board_state_target(rom,state,target_vram);
    if(rc==T64V_ROM_ERR_BOUND) {
        *target_vram=ORIGINAL_BOARD_WORKER_EXIT;
        return T64V_ROM_OK;
    }
    return rc;
}
