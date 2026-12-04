#ifndef T64V_PIECE_PROMOTE_H
#define T64V_PIECE_PROMOTE_H
#include <stdint.h>

/* Original Tetris 64 at N64 VRAM 0x800159D8..0x80015A34.
 * This source-only native C reconstructs the promotion of preview
 * fields +0x366..+0x372 into active piece +0x348..+0x35E, resetting
 * original positional offset and lock-related counters.
 *
 * Names for +0x36A/+0x36C and +0x34E are provisional. Raw words are
 * preserved regardless of shape mode rather than invented mappings.
 */
typedef struct {
    int16_t preview_group;       /* original board +0x366 */
    int16_t preview_size_flag;   /* +0x368 */
    int16_t preview_position_x;  /* +0x36A */
    int16_t preview_position_y;  /* +0x36C */
    int16_t preview_variant;     /* +0x36E */
    int16_t preview_extra;       /* +0x370 */
    int16_t preview_selector;    /* +0x372 */
    int16_t original_interval;   /* +0x326 */

    int16_t active_group;        /* +0x348 */
    int16_t active_size_flag;    /* +0x34A */
    int16_t active_variant;      /* +0x34C */
    int16_t active_extra;        /* +0x34E */
    int16_t active_selector;     /* +0x350 */
    int16_t active_display_selector; /* +0x352 */
    int16_t pending_offset;      /* +0x354 */
    int16_t other_offset;        /* +0x356 */
    int16_t piece_x;             /* +0x358 */
    int16_t piece_y;             /* +0x35A */
    int16_t remaining_interval;  /* +0x35E */
    int16_t lock_countdown;      /* +0x360 */
    int16_t field_362;           /* +0x362 */
    int16_t field_364;           /* +0x364 */
} T64VPiecePromotion;

void t64v_promote_preview_piece(T64VPiecePromotion *s);
#endif
