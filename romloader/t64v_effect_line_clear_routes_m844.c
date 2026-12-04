#include "t64v_effect_line_clear_routes_m844.h"
#include "t64v_board_buffers_internal.h"

int t64v_effect_line_clear_preview_m844(
    const T64VEffectEventTableM839 *table,
    const uint8_t counters[T64V_EFFECT_EVENT_CHANNELS_M839],
    int16_t record_limit,
    uint32_t original_event_mask,
    unsigned completed, unsigned live_single_player, unsigned audio_disabled,
    T64VEffectGameplayPreviewM840 *out)
{
    if (!table || !counters || !out || completed > 1U ||
        live_single_player > 1U || audio_disabled > 1U ||
        (original_event_mask & ~UINT32_C(0x7fff)))
        return T64V_ROM_ERR_PARAM;
    const T64VBoardBuffer regions[] = {
        {table, sizeof *table},
        {counters, T64V_EFFECT_EVENT_CHANNELS_M839},
        {out, sizeof *out},
    };
    if (!t64v_board_buffers_disjoint(regions, sizeof regions / sizeof regions[0]))
        return T64V_ROM_ERR_PARAM;

    T64VEffectGameplayPreviewM840 next = {0};
    next.observed_event_mask = original_event_mask;
    if (completed && live_single_player && !audio_disabled)
        next.eligible_verified_mask =
            original_event_mask & T64V_SOURCE_EFFECT_GAMEPLAY_MARKED_M844;
    next.withheld_event_mask =
        original_event_mask & ~next.eligible_verified_mask;
    /* M839 independently reads and bounds the authenticated source
     * 15-channel variants. This preview never turns a marked-row
     * *counter* or a button into an audio request: only actual
     * source-emitted bits may reach the original request planner. */
    int rc = t64v_effect_event_plan_m839(
        table, counters, record_limit, next.eligible_verified_mask,
        audio_disabled, &next.candidate_records);
    if (rc) return rc;
    *out = next;
    return T64V_ROM_OK;
}
