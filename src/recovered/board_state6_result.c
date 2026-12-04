#include "board_state6_result.h"
#include "board_state6_predicate.h"

int16_t t64v_original_state6_after_predicate(
    uint8_t board[T64V_MARKED_ROWS_BOARD_BYTES],
    int32_t predicate_result,uint16_t *original_global_player_mask) {
    if(!board || !original_global_player_mask)
        return INT16_MIN;
    if(predicate_result!=0) {
        const uint32_t index=
            (uint32_t)(int32_t)t64v_read_be16(board+0x312U)&31U;
        const uint32_t bit=UINT32_C(1)<<index;
        t64v_write_be16(board+0x328U,0);
        t64v_write_be16(board+0x31AU,8);
        board[0x32AU]=1;
        *original_global_player_mask=(uint16_t)(
            *original_global_player_mask|(uint16_t)bit);
    } else {
        const int32_t raw_mode=t64v_read_be16(board+0x2E8U);
        const int32_t original_counter=t64v_read_be16(board+0x338U);
        if(raw_mode==2 && original_counter>=25) {
            t64v_write_be16(board+0x328U,-1);
            t64v_write_be16(board+0x31AU,8);
            board[0x32AU]=1;
        } else {
            t64v_write_be16(board+0x340U,20);
            t64v_write_be16(board+0x31AU,7);
        }
    }
    return t64v_read_be16(board+0x31AU);
}


int16_t t64v_original_state6_with_scan(
    uint8_t board[T64V_MARKED_ROWS_BOARD_BYTES],
    int16_t original_predicate_global_state,
    uint16_t *original_global_player_mask) {
    int32_t predicate;
    if(!board || !original_global_player_mask)
        return INT16_MIN;
    predicate=t64v_original_state6_predicate(
        board,original_predicate_global_state);
    if(predicate<0)
        return INT16_MIN;
    return t64v_original_state6_after_predicate(
        board,predicate,original_global_player_mask);
}
