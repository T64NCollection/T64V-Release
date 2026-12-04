#include "board_state7_countdown.h"

int16_t t64v_original_board_state7_after_step(
    uint8_t board[T64V_MARKED_ROWS_BOARD_BYTES]) {
    int32_t timer=t64v_read_be16(board+0x340U);
    const uint16_t flags=(uint16_t)t64v_read_be16(board+0x320U);
    /* Original MIPS beqzl at 0x800139D4:
     * bit0x400 set -> first decrement/SH/LH,
     * then common second decrement/SH/LH.
     * bit0x400 unset -> first decrement omitted.
     */
    if((flags&UINT16_C(0x0400))!=0U) {
        t64v_write_be16(board+0x340U,(int16_t)(uint16_t)(timer-1));
        timer=t64v_read_be16(board+0x340U);
    }
    t64v_write_be16(board+0x340U,(int16_t)(uint16_t)(timer-1));
    timer=t64v_read_be16(board+0x340U);
    if(timer<=0)
        t64v_write_be16(board+0x31AU,0);
    /* Original source resets these on BOTH outcomes, via
     * a branch-likely delay-slot store, and an unconditional
     * exit branch delay slot 32-bit store.
     */
    t64v_write_be16(board+0x346U,0);
    board[0x2DCU]=0;
    board[0x2DDU]=0;
    board[0x2DEU]=0;
    board[0x2DFU]=0;
    return t64v_read_be16(board+0x31AU);
}
