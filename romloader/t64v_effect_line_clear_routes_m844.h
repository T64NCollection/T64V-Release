#ifndef T64V_EFFECT_LINE_CLEAR_ROUTES_M844_H
#define T64V_EFFECT_LINE_CLEAR_ROUTES_M844_H

#include "t64v_effect_gameplay_routes_m840.h"

/* Original source 0x80016D00 marked-row metadata ORs bit 3 after
 * 1, 2 or 3 completed marked rows, or bit 4 after 4+ rows.
 * Verified with the original Nintendo 64 ROM MIPS and the M839
 * 15-channel sound-request consumer. These are distinct from
 * bit 2 (post-clear animation-completed). Do NOT synthesize these
 * bits from a Vita line counter: use the COMMITTED original game's
 * filtered-event word after real single-player simulation ticks. */
enum {
    T64V_SOURCE_EFFECT_MARKED_ROWS_1_TO_3_M844 = 1U << 3,
    T64V_SOURCE_EFFECT_MARKED_ROWS_4_PLUS_M844 = 1U << 4,
    T64V_SOURCE_EFFECT_GAMEPLAY_MARKED_M844 =
        T64V_SOURCE_EFFECT_GAMEPLAY_VERIFIED_M840 |
        T64V_SOURCE_EFFECT_MARKED_ROWS_1_TO_3_M844 |
        T64V_SOURCE_EFFECT_MARKED_ROWS_4_PLUS_M844
};

/* Opt-in, side-effect-free M844 variant of M840 preview. The source
 * event bits 0..4 are eligible only when the caller independently
 * proves a successful live single-player frame with audio enabled.
 * Higher 10 event bits remain withheld. No sound is produced and
 * no original-ROM waveform or table is copied.
 * Return 0 on success or negative on invalid/alias input, leaving
 * output unchanged on error. Exact original M839 request plans. */
int t64v_effect_line_clear_preview_m844(
    const T64VEffectEventTableM839 *table,
    const uint8_t counters[T64V_EFFECT_EVENT_CHANNELS_M839],
    int16_t record_limit,
    uint32_t original_event_mask,
    unsigned completed, unsigned live_single_player, unsigned audio_disabled,
    T64VEffectGameplayPreviewM840 *out);

#endif
