#ifndef T64V_SCORE_AWARD_COMMIT_M408_H
#define T64V_SCORE_AWARD_COMMIT_M408_H
#include "marked_rows.h"
#include <stdint.h>

/* M408 original Nintendo 64 N64 source 0x80012F0C..0x80012F90.
 * Original caller 0x800136E0, AFTER original line progress and
 * global per-player progress export, BEFORE postclear speed refresh.
 *
 * Source board+0x2DC is the actual ROM-backed pending cleared-row
 * award from original 0x80016D00..0x80016FBC (and other producers);
 * +0x2D4 accumulated target; +0x2CC high-water milestone.
 * +0x2D8 separately animated DISPLAY is not changed in this routine;
 * recovered 0x80012F94 board-worker epilogue updates it later.
 *
 * The original 0x80025FF0 global status/notification subcall is
 * OUTSIDE this segment. When it would occur, the helper signals
 * *notify_requested=1 but does NOT purport to reproduce that nested
 * global mutation. In this case the original caller also overwrites
 * the event word to 0x2000 (does not OR it).
 *
 * Returns 1 exactly as the original segment, or -1 on null/invalid
 * pointers WITHOUT changing supplied board/event/notify.
 * NO Nintendo assets, ROM tables or score constants embedded.
 */
int t64v_original_score_award_commit_m408(
    uint8_t board[T64V_MARKED_ROWS_BOARD_BYTES],
    int16_t original_global_mode,
    uint32_t *original_event_word,
    int *notify_requested);
#endif
