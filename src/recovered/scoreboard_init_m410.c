#include "scoreboard_init_m410.h"
#include <stdint.h>

static int16_t original_signed16(const uint8_t *p)
{
    uint16_t v=t64v_read_be16(p);
    return (v & UINT16_C(0x8000))?
        (int16_t)((int32_t)v-INT32_C(65536)):(int16_t)v;
}

int t64v_original_scoreboard_init_m410(
    uint8_t board[T64V_MARKED_ROWS_BOARD_BYTES],
    int original_fresh_game_flag,
    int16_t original_global_mode,
    const uint8_t *original_saved_record_ram,
    size_t original_saved_record_ram_bytes)
{
    uint32_t record;
    int16_t mode,category;
    size_t index=0U;
    if(board==0)return -1;
    mode=original_signed16(board+0x2e8U);
    category=original_signed16(board+0x2e6U);
    if(original_global_mode<2 && mode!=0 && original_fresh_game_flag!=0) {
        /* Exact original MIPS signed mode/category arithmetic:
         * +0x800DFA24+mode*40+category*120.
         * Original would read arbitrarily out of bounds; native
         * deliberately declines unsupported negative/large indices.
         */
        if(mode<0 || category<0 ||
           (size_t)mode>(SIZE_MAX-4U)/40U ||
           (size_t)category>(SIZE_MAX-4U)/120U)
            return -1;
        index=(size_t)mode*40U+(size_t)category*120U;
        if(index>original_saved_record_ram_bytes ||
           original_saved_record_ram_bytes-index<4U ||
           original_saved_record_ram==0)
            return -1;
    }
    if(original_fresh_game_flag!=0) {
        t64v_write_be32(board+0x2d4U,0U);
        t64v_write_be32(board+0x2d8U,0U);
    }
    t64v_write_be16(board+0x2e0U,0U);
    t64v_write_be32(board+0x2dcU,0U);
    if(original_global_mode>=2 || mode==0)
        t64v_write_be32(board+0x2ccU,0U);
    else if(original_fresh_game_flag!=0)
        t64v_write_be32(board+0x2ccU,
            t64v_read_be32(original_saved_record_ram+index));
    record=t64v_read_be32(board+0x2ccU);
    t64v_write_be32(board+0x2d0U,record);
    return 0;
}
