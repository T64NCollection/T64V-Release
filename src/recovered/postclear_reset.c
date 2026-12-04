#include "postclear_reset.h"
#include <string.h>

void t64v_original_reset_marked_rows(
    uint8_t board[T64V_MARKED_ROWS_BOARD_BYTES]) {
    /* Original: ADDIU a0,a0,+0x8C8; a1=0; a2=0x22;
     * JAL original N64 0x80039F40 (memset).
     */
    memset(board+0x8C8U,0,34U);
}
