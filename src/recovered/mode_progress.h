#ifndef T64V_MODE_PROGRESS_H
#define T64V_MODE_PROGRESS_H
#include "marked_rows.h"
#include <stdint.h>

/* Original Japanese N64 resident 0x80017C88..0x80017CE8.
 * Source ROM semantics based on signed halfword mode at
 * board+0x2E8, base at +0x332, existing progress at +0x32E:
 * raw mode0: arithmetic accumulator >>2 + signed base
 * raw mode1 or3: signed accumulator/10 (toward zero) + base
 * raw mode2: return signed current progress at +0x32E
 * other raw modes: return input accumulator unchanged.
 *
 * Original caller 0x80013680 passes signed board+0x338 as
 * accumulator and stores (short)return into board+0x32E.
 * Raw numeric mode IDs are not proven menu gameplay labels.
 */
int32_t t64v_original_mode_progress(
    const uint8_t board[T64V_MARKED_ROWS_BOARD_BYTES],
    int32_t accumulator);
#endif
