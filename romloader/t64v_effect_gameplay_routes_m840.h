#ifndef T64V_EFFECT_GAMEPLAY_ROUTES_M840_H
#define T64V_EFFECT_GAMEPLAY_ROUTES_M840_H

#include "t64v_effect_event_map_m839.h"

/* The *original* N64 game raises these bits in distinct recovered source
 * routines. These are source-event semantics, NOT proof that the external
 * original audio handles equal the bank B1 sound-record ordinals.
 * HORIZONTAL_SECOND_CHECK is NOT every sideways move or key press. */
enum {
    T64V_SOURCE_EFFECT_ROTATION_M840 = 1U << 0,
    T64V_SOURCE_EFFECT_HORIZONTAL_SECOND_CHECK_M840 = 1U << 1,
    T64V_SOURCE_EFFECT_POSTCLEAR_ANIMATION_DONE_M840 = 1U << 2,
    T64V_SOURCE_EFFECT_GAMEPLAY_VERIFIED_M840 = 7U
};

typedef struct {
    uint32_t observed_event_mask;
    uint32_t eligible_verified_mask; /* known source bits in active frame */
    uint32_t withheld_event_mask;    /* never silently reinterpret bits */
    T64VEffectEventPlanM839 candidate_records;
} T64VEffectGameplayPreviewM840;

/* Main-thread-only, side-effect-free preview from a COMMITTED source frame.
 * Caller must independently establish that the frame is live single-player
 * gameplay and completed; for muted/paused/menu/multiplayer/failed frames all
 * events are withheld. No music/output/ROM read or per-frame allocation.
 * The known three source events are routed through original M839 counters,
 * gain bit patterns and record groups. Unmapped bits stay withheld.
 * This API does NOT trigger audio, assign external handle IDs, or mutate
 * the input counters; no VPK currently calls it.
 *
 * Exact enum flags only for completed/live_single_player/audio_disabled.
 * Returns 0 on success or negative on malformed source/table/overlap,
 * leaving *out unchanged on any failure. */
int t64v_effect_gameplay_preview_m840(
    const T64VEffectEventTableM839 *table,
    const uint8_t counters[T64V_EFFECT_EVENT_CHANNELS_M839],
    int16_t record_limit,
    uint32_t original_event_mask,
    unsigned completed, unsigned live_single_player, unsigned audio_disabled,
    T64VEffectGameplayPreviewM840 *out);

#endif
