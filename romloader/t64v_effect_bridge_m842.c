#include "t64v_effect_bridge_m842.h"
#include "t64v_board_buffers_internal.h"
#ifdef T64V_READY_LINE_CLEAR_EFFECTS_M844
#include "t64v_effect_line_clear_routes_m844.h"
#endif
#include <string.h>
#ifdef T64V_PROGRESS_AUDIO_M966
#include "t64v_progress_audio_boundary_m966.h"
#endif
#ifdef T64V_ATTACK_AUDIO_M964
#include "t64v_attack_audio_boundary_m963.h"
#endif

static int isolated(const T64VEffectBridgeM842 *bridge,
                    const T64VEffectRequestM842 *out)
{
    const T64VBoardBuffer b[] = {{bridge, sizeof *bridge},
                                {out, sizeof *out}};
    return t64v_board_buffers_disjoint(b, 2);
}

int t64v_effect_bridge_open_m842(T64VRom *rom,
                                 const T64VMusicBank *effect_bank,
                                 T64VEffectBridgeM842 *out)
{
    if (!rom || !effect_bank || !out)
        return T64V_ROM_ERR_PARAM;
    const T64VBoardBuffer b[] = {
        {rom, sizeof *rom}, {rom->cache, rom->cache_size},
        {effect_bank, sizeof *effect_bank},
        {effect_bank->control, effect_bank->length}, {out, sizeof *out},
    };
    if (!t64v_board_buffers_disjoint(b, sizeof b / sizeof b[0]))
        return T64V_ROM_ERR_PARAM;
    if (!rom->file || !rom->fully_verified)
        return T64V_ROM_ERR_REVISION;
    T64VEffectBridgeM842 next = {0};
    int rc = t64v_rom_effect_event_table_m839(rom, &next.table);
    if (rc) return rc;
    rc = t64v_original_effect_registration_m841(effect_bank, 82, 1,
                                                &next.handles);
    if (rc) return rc;
    next.configured = 1;
    *out = next;
    return T64V_ROM_OK;
}

int t64v_effect_bridge_round_m842(T64VEffectBridgeM842 *bridge,
                                  unsigned enter)
{
    if (!bridge || bridge->configured != 1 || enter > 1)
        return T64V_ROM_ERR_PARAM;
    if (enter && bridge->armed)
        return T64V_ROM_ERR_PARAM;
    /* The owner calls this at every actual round retirement and once
     * after the next READY selection. No stale queued sound survives. */
    memset(bridge->counters, 0, sizeof bridge->counters);
    memset(bridge->queue, 0, sizeof bridge->queue);
    bridge->next = bridge->count = 0;
    bridge->armed = enter;
    bridge->last_observed = bridge->last_withheld = 0;
    ++bridge->generation;
    return 0;
}

int t64v_effect_bridge_suspend_m842(T64VEffectBridgeM842 *bridge)
{
    if (!bridge || bridge->configured != 1 || bridge->armed != 1 ||
        bridge->next >= T64V_EFFECT_BRIDGE_QUEUE_M842 ||
        bridge->count > T64V_EFFECT_BRIDGE_QUEUE_M842)
        return T64V_ROM_ERR_PARAM;
    memset(bridge->queue, 0, sizeof bridge->queue);
    bridge->next = bridge->count = 0;
    bridge->last_observed = bridge->last_withheld = 0;
    ++bridge->generation;
    return 0;
}

static int level_from_original_gain(uint32_t bits, uint8_t *level)
{
    float gain;
    memcpy(&gain, &bits, sizeof gain);
    if (!(gain > 0.0f) || gain > 1.0f)
        return T64V_ROM_ERR_BOUND;
    unsigned scaled = (unsigned)(gain * 127.0f + 0.5f);
    *level = (uint8_t)(scaled > 127 ? 127 : scaled);
    return 0;
}

/* Commit an already validated source plan as one FIFO transaction.
 * Both gameplay owners use the identical record/gain/queue path. */
static int stage_plan(T64VEffectBridgeM842 *bridge,uint32_t original_filtered_event,
                      uint32_t eligible,const T64VEffectEventPlanM839 *plan)
{
    const unsigned count = plan->record_count;
    if (count > T64V_EFFECT_BRIDGE_QUEUE_M842 - bridge->count) {
        ++bridge->dropped_ticks;
        bridge->dropped_records += count;
        bridge->last_observed = original_filtered_event;
        bridge->last_withheld = original_filtered_event;
        return 1;
    }

    T64VEffectRequestM842 next[T64V_EFFECT_EVENT_MAX_REQUESTS_M839] = {{0}};
    for (unsigned i = 0; i < count; ++i) {
        const unsigned ordinal = plan->record_slots[i];
        if (ordinal >= bridge->handles.registered ||
            bridge->handles.sound_ordinal[ordinal] != ordinal ||
            bridge->handles.original_initial_handle[ordinal] != (int16_t)ordinal)
            return T64V_ROM_ERR_BOUND;
        uint8_t level;
        int rc = level_from_original_gain(plan->gain_bits[i], &level);
        if (rc) return rc;
        next[i] = (T64VEffectRequestM842){
            .record = (uint8_t)ordinal, .level = level, .pan = 64,
            .priority = 5,
        };
    }

    /* All checking is finished. Commit one whole game tick. */
    memcpy(bridge->counters, plan->counters,
           sizeof bridge->counters);
    for (unsigned i = 0; i < count; ++i) {
        unsigned pos = (bridge->next + bridge->count) % T64V_EFFECT_BRIDGE_QUEUE_M842;
        bridge->queue[pos] = next[i];
        ++bridge->count;
    }
    bridge->admitted_records += count;
    bridge->last_observed = original_filtered_event;
    bridge->last_withheld = original_filtered_event &
        ~eligible;
    return 0;
}

int t64v_effect_bridge_stage_m842(T64VEffectBridgeM842 *bridge,
                                  uint32_t original_filtered_event,
                                  unsigned completed, unsigned active_single,
                                  unsigned muted)
{
    if (!bridge || bridge->configured != 1 || bridge->armed > 1 ||
        completed > 1 || active_single > 1 || muted > 1 ||
        bridge->next >= T64V_EFFECT_BRIDGE_QUEUE_M842 ||
        bridge->count > T64V_EFFECT_BRIDGE_QUEUE_M842)
        return T64V_ROM_ERR_PARAM;
    T64VEffectGameplayPreviewM840 preview;
#ifdef T64V_READY_LINE_CLEAR_EFFECTS_M844
    /* M844 additionally admits the ORIGINAL source's marked-row 1..3
     * and 4+ event groups. Never infer from a local score/line count. */
    int rc = t64v_effect_line_clear_preview_m844(
#else
    int rc = t64v_effect_gameplay_preview_m840(
#endif
        &bridge->table, bridge->counters, T64V_ORIGINAL_EFFECT_HANDLES_M841,
        original_filtered_event & UINT32_C(0x7fff), completed,
        active_single && bridge->armed, muted, &preview);
    if (rc) return rc;

    return stage_plan(bridge,original_filtered_event,preview.eligible_verified_mask,
                      &preview.candidate_records);
}

#ifdef T64V_MULTI_AUDIO_M961
int t64v_effect_bridge_stage_multi_m961(T64VEffectBridgeM842 *bridge,uint32_t verified_mask)
{
    if(!verified_mask||(verified_mask&~UINT32_C(31))||!bridge||bridge->armed!=1)
        return T64V_ROM_ERR_PARAM;
    /* M960 proves multi ownership; M844 is the same authenticated
     * source-event-to-record map, not a second independent player. */
    return t64v_effect_bridge_stage_m842(bridge,verified_mask,1,1,0);
}
#endif

#ifdef T64V_ATTACK_AUDIO_M964
int t64v_effect_bridge_stage_attack_m964(T64VEffectBridgeM842 *bridge,uint32_t verified_mask)
{
    if(!bridge||bridge->configured!=1||bridge->armed!=1||
       !verified_mask||(verified_mask&~T64V_MULTI_EFFECT_MASK_M964)||
       bridge->next>=T64V_EFFECT_BRIDGE_QUEUE_M842||
       bridge->count>T64V_EFFECT_BRIDGE_QUEUE_M842)
        return T64V_ROM_ERR_PARAM;
    /* One M839 plan per committed tick: combined gameplay/attack
     * groups retain original increasing-bit order and atomic capacity.
     * Never route arbitrary scene/menu/result bits into this owner. */
    T64VEffectEventPlanM839 plan;
    int rc=t64v_effect_event_plan_m839(&bridge->table,bridge->counters,
                T64V_ORIGINAL_EFFECT_HANDLES_M841,verified_mask,0,&plan);
    if(rc)return rc;
    return stage_plan(bridge,verified_mask,verified_mask,&plan);
}
#endif

#ifdef T64V_PROGRESS_AUDIO_M966
int t64v_effect_bridge_stage_progress_m966(T64VEffectBridgeM842 *bridge,uint32_t verified_mask)
{
    if(!bridge||bridge->configured!=1||bridge->armed!=1||
       !verified_mask||(verified_mask&~T64V_SINGLE_AUDIO_MASK_M966)||
       bridge->next>=T64V_EFFECT_BRIDGE_QUEUE_M842||bridge->count>T64V_EFFECT_BRIDGE_QUEUE_M842)
        return T64V_ROM_ERR_PARAM;
    T64VEffectEventPlanM839 plan;
    int rc=t64v_effect_event_plan_m839(&bridge->table,bridge->counters,
        T64V_ORIGINAL_EFFECT_HANDLES_M841,verified_mask,0,&plan);
    if(rc)return rc;
    return stage_plan(bridge,verified_mask,verified_mask,&plan);
}
#endif

int t64v_effect_bridge_peek_m842(const T64VEffectBridgeM842 *bridge,
                                 T64VEffectRequestM842 *out)
{
    if (!bridge || !out || bridge->configured != 1 ||
        bridge->armed != 1 || bridge->next >= T64V_EFFECT_BRIDGE_QUEUE_M842 ||
        bridge->count > T64V_EFFECT_BRIDGE_QUEUE_M842 ||
        !isolated(bridge, out))
        return T64V_ROM_ERR_PARAM;
    if (!bridge->count)
        return 0;
    *out = bridge->queue[bridge->next];
    return 1;
}

int t64v_effect_bridge_consume_m842(T64VEffectBridgeM842 *bridge)
{
    if (!bridge || bridge->configured != 1 || bridge->armed != 1 ||
        !bridge->count || bridge->next >= T64V_EFFECT_BRIDGE_QUEUE_M842 ||
        bridge->count > T64V_EFFECT_BRIDGE_QUEUE_M842)
        return T64V_ROM_ERR_PARAM;
    bridge->queue[bridge->next] = (T64VEffectRequestM842){0};
    bridge->next = (bridge->next + 1U) % T64V_EFFECT_BRIDGE_QUEUE_M842;
    --bridge->count;
    ++bridge->completed_records;
    return 0;
}
