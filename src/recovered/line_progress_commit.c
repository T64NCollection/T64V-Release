#include "line_progress_commit.h"
#include "mode_progress.h"
#include <stdint.h>

int32_t t64v_original_commit_line_progress(
    uint8_t board[T64V_MARKED_ROWS_BOARD_BYTES]) {
    const int32_t adjustment=
        (int32_t)t64v_read_be16(board+0x33C)
        +(int32_t)t64v_read_be16(board+0x346)-2;
    if(adjustment>0) {
        uint32_t counter=(uint32_t)(int32_t)t64v_read_be16(board+0x300);
        t64v_write_be16(board+0x300,(int16_t)(uint16_t)(
            counter+(uint32_t)adjustment));
    }
    {
        const int32_t value=t64v_original_mode_progress(
            board,t64v_read_be16(board+0x338));
        t64v_write_be16(board+0x32E,(int16_t)(uint16_t)value);
    }
    return adjustment;
}
