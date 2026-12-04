#include "board_state_latch.h"

void t64v_original_board_state_latch(
    uint8_t board[T64V_MARKED_ROWS_BOARD_BYTES]) {
    const int16_t previous=t64v_read_be16(board+0x318U);
    const int16_t next=t64v_read_be16(board+0x31AU);
    t64v_write_be16(board+0x316U,previous);
    t64v_write_be16(board+0x318U,next);
}
