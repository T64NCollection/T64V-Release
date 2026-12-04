#include "board_step_dispatch.h"

int t64v_original_board_step_dispatch(
    uint8_t board[T64V_MARKED_ROWS_BOARD_BYTES],
    int32_t original_a1,T64VBoardStepInvoke invoke,void *opaque) {
    int rc;
    if(!board || !invoke)return -1;
    /* Original board-step MIPS 0x80013318 branches on
     * full 32-bit a1, not its signed/unsigned sign or bit0.
     */
    rc=invoke(opaque,T64V_STEP_ROTATION,original_a1==0?1:0,board);
    if(rc!=0)return rc;
    rc=invoke(opaque,T64V_STEP_LATERAL,0,board);
    if(rc!=0)return rc;
    if(original_a1!=0) {
        rc=invoke(opaque,T64V_STEP_GRAVITY,0,board);
        if(rc!=0)return rc;
        rc=invoke(opaque,T64V_STEP_SMOOTH,0,board);
        if(rc!=0)return rc;
    } else {
        rc=invoke(opaque,T64V_STEP_SMOOTH,0,board);
        if(rc!=0)return rc;
        rc=invoke(opaque,T64V_STEP_INTERVAL,0,board);
        if(rc!=0)return rc;
        t64v_write_be16(board+0x35EU,
                        t64v_read_be16(board+0x326U));
    }
    return 4;
}
