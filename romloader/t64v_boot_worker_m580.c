#include "t64v_boot_worker_m580.h"
#include "t64v_boot_dispatch_m586_internal.h"
#include "t64v_board_buffers_internal.h"
#include "../src/recovered/marked_rows.h"
#include "../src/recovered/scene_input_aggregate.h"
#include "../src/recovered/scene_input_clear.h"
#include "../src/recovered/scene_state3.h"
#include "../src/recovered/scene_states_0_2.h"

#include <string.h>

typedef struct {
    T64VRom *rom;
    T64VBootWorkerM580 *state;
    T64VBootWorkerHookM580 external;
    void *external_context;
    T64VBootWorkerReportM580 *report;
    int failed;
    T64VBootDispatchM586 boundary;
    void *boundary_context;
    T64VBootModeBodyM601 mode_body;
    void *mode_context;
} T64VBootBridgeM580;

static int16_t read_s16(const uint8_t *bytes, size_t offset)
{
    return (int16_t)t64v_read_be16(bytes + offset);
}

static void sync_from_worker(
    T64VBootWorkerM580 *state,
    const T64VOriginalWorkerIteration *worker)
{
    memcpy(state->scene, worker->live, sizeof worker->live);
    state->output_pending = worker->pending;
    state->auxiliary_busy = worker->busy;
    state->globals.resource = worker->tick_available;
    state->worker_event = worker->event_word;
    state->frame_token = worker->frame_token;
}

static void sync_to_worker(
    const T64VBootWorkerM580 *state,
    T64VOriginalWorkerIteration *worker)
{
    memcpy(worker->live, state->scene, sizeof worker->live);
    worker->pending = state->output_pending;
    worker->busy = state->auxiliary_busy;
    worker->tick_available = state->globals.resource;
    worker->event_word = state->worker_event;
    worker->frame_token = state->frame_token;
}

static void load_scene012(
    const T64VBootWorkerM580 *state,
    T64VOriginalSceneState012 *scene)
{
    scene->scene_current = read_s16(state->scene, 20U);
    scene->scene_desired = read_s16(state->scene, 24U);
    scene->scene_transition = read_s16(state->scene, 22U);
    scene->scene_saved = read_s16(state->scene, 26U);
    scene->wait_counter = read_s16(state->scene, 8U);
    scene->output_pending = state->output_pending;
    scene->auxiliary_busy = state->auxiliary_busy;
    scene->dispatch_token = state->dispatch_token;
}

static void save_scene012(
    T64VBootWorkerM580 *state,
    const T64VOriginalSceneState012 *scene)
{
    t64v_write_be16(state->scene + 20U, (uint16_t)scene->scene_current);
    t64v_write_be16(state->scene + 24U, (uint16_t)scene->scene_desired);
    t64v_write_be16(state->scene + 22U, (uint16_t)scene->scene_transition);
    t64v_write_be16(state->scene + 26U, (uint16_t)scene->scene_saved);
    t64v_write_be16(state->scene + 8U, (uint16_t)scene->wait_counter);
    state->output_pending = scene->output_pending;
    state->auxiliary_busy = scene->auxiliary_busy;
    state->dispatch_token = scene->dispatch_token;
}

static void load_scene3(
    const T64VBootWorkerM580 *state,
    T64VOriginalSceneState3 *scene)
{
    scene->current = read_s16(state->scene, 20U);
    scene->desired = read_s16(state->scene, 24U);
    scene->transition = read_s16(state->scene, 22U);
    scene->saved = read_s16(state->scene, 26U);
    scene->wait_counter = read_s16(state->scene, 8U);
    scene->phase_counter = read_s16(state->scene, 12U);
    scene->phase_period = read_s16(state->scene, 14U);
    scene->phase_flag = state->scene[328];
    scene->output_pending = state->output_pending;
    scene->auxiliary_busy = state->auxiliary_busy;
    scene->global_event = state->scene_event;
    scene->dispatch_token = state->dispatch_token;
}

static void save_scene3(
    T64VBootWorkerM580 *state,
    const T64VOriginalSceneState3 *scene)
{
    t64v_write_be16(state->scene + 20U, (uint16_t)scene->current);
    t64v_write_be16(state->scene + 24U, (uint16_t)scene->desired);
    t64v_write_be16(state->scene + 22U, (uint16_t)scene->transition);
    t64v_write_be16(state->scene + 26U, (uint16_t)scene->saved);
    t64v_write_be16(state->scene + 8U, (uint16_t)scene->wait_counter);
    t64v_write_be16(state->scene + 12U, (uint16_t)scene->phase_counter);
    t64v_write_be16(state->scene + 14U, (uint16_t)scene->phase_period);
    state->scene[328] = scene->phase_flag;
    state->output_pending = scene->output_pending;
    state->auxiliary_busy = scene->auxiliary_busy;
    state->scene_event = scene->global_event;
    state->dispatch_token = scene->dispatch_token;
}

static int apply_leaf(
    T64VBootBridgeM580 *bridge,
    T64VBootLeafM579 leaf)
{
    int rc = t64v_rom_boot_leaf_m579(
        bridge->rom,
        leaf,
        bridge->state->scene,
        bridge->state->pads,
        &bridge->state->globals);
    if (rc != 0) {
        bridge->failed = rc;
        return -1;
    }
    bridge->report->boot_leaf_calls++;
    return 0;
}

static int apply_transition(T64VBootBridgeM580 *bridge)
{
    if (t64v_original_four_slot_input_clear(
            bridge->state->pads, UINT32_C(15)) != 0) {
        bridge->failed = T64V_ROM_ERR_PARAM;
        return -1;
    }
    bridge->report->transition_calls++;
    return 0;
}

static void invoke_scene012(
    void *opaque,
    int callback,
    T64VOriginalSceneState012 *scene)
{
    T64VBootBridgeM580 *bridge = (T64VBootBridgeM580 *)opaque;
    T64VBootLeafM579 leaf;

    if (!bridge || !scene || bridge->failed) {
        if (bridge) {
            bridge->failed = T64V_ROM_ERR_PARAM;
        }
        return;
    }
    save_scene012(bridge->state, scene);
    if (callback == T64V_SCENE_TRANSITION) {
        if (apply_transition(bridge) != 0) {
            return;
        }
    } else {
        if (callback == T64V_SCENE_0_ACTIVE) {
            leaf = T64V_BOOT_PHASE0;
        } else if (callback == T64V_SCENE_1_START) {
            leaf = T64V_BOOT_PHASE1;
        } else if (callback == T64V_SCENE_2_START) {
            leaf = T64V_BOOT_PHASE2;
        } else {
            bridge->failed = T64V_ROM_ERR_PARAM;
            return;
        }
        if (apply_leaf(bridge, leaf) != 0) {
            return;
        }
    }
    load_scene012(bridge->state, scene);
}

static void invoke_scene3(
    void *opaque,
    int callback,
    T64VOriginalSceneState3 *scene)
{
    T64VBootBridgeM580 *bridge = (T64VBootBridgeM580 *)opaque;
    T64VBootLeafM579 leaf;

    if (!bridge || !scene || bridge->failed) {
        if (bridge) {
            bridge->failed = T64V_ROM_ERR_PARAM;
        }
        return;
    }
    save_scene3(bridge->state, scene);
    if (callback == T64V_SCENE3_TRANSITION) {
        if (apply_transition(bridge) != 0) {
            return;
        }
    } else {
        if (callback == T64V_SCENE3_INPUT) {
            leaf = T64V_BOOT_TITLE_CONFIRM;
        } else if (callback == T64V_SCENE3_NEGATIVE_WAIT) {
            leaf = T64V_BOOT_TITLE_TIMEOUT;
        } else {
            bridge->failed = T64V_ROM_ERR_PARAM;
            return;
        }
        if (apply_leaf(bridge, leaf) != 0) {
            return;
        }
    }
    load_scene3(bridge->state, scene);
}

static int dispatch_boot_scene(T64VBootBridgeM580 *bridge)
{
    T64VOriginalSceneInputAggregate input;
    int scene_index;
    int callbacks;

    if (t64v_original_scene_input_aggregate(
            bridge->state->pads, &input) != 0) {
        return -1;
    }
    bridge->report->input_flags = input.flags_or;
    bridge->report->input_counter_sum = input.counters_sum;
    bridge->state->dispatch_token = 0U;
    scene_index = read_s16(bridge->state->scene, 20U);
    bridge->report->dispatched_scene = scene_index;

    if (scene_index >= 0 && scene_index <= 2) {
        T64VOriginalSceneState012 scene;
        load_scene012(bridge->state, &scene);
        callbacks = t64v_original_scene_state_0_2(
            scene_index,
            &scene,
            input.flags_or,
            invoke_scene012,
            bridge);
        if (callbacks < 0 || bridge->failed) {
            return -1;
        }
        save_scene012(bridge->state, &scene);
        return 0;
    }
    if((scene_index==4||scene_index==6||scene_index==8||scene_index==10||
        (scene_index>=12&&scene_index<=17)) && bridge->mode_body)return bridge->mode_body(bridge->mode_context,bridge->state);
    if (scene_index == 3) {
        T64VOriginalSceneState3 scene;
        load_scene3(bridge->state, &scene);
        callbacks = t64v_original_scene_state3(
            &scene,
            input.flags_or,
            invoke_scene3,
            bridge);
        if (callbacks < 0 || bridge->failed) {
            return -1;
        }
        save_scene3(bridge->state, &scene);
        return 0;
    }
    return -1;
}

static int worker_bridge(
    void *opaque,
    enum T64VOriginalWorkerCallback kind,
    T64VOriginalWorkerIteration *worker,
    uint32_t a0,
    uint32_t a1,
    uint32_t a2)
{
    T64VBootBridgeM580 *bridge = (T64VBootBridgeM580 *)opaque;

    if (!bridge || !worker) {
        return -1;
    }
    sync_from_worker(bridge->state, worker);
    if (kind == T64V_ORIGINAL_WORKER_DISPATCH) {
        if (bridge->boundary && bridge->boundary(bridge->boundary_context,bridge->state,0)) return -1;
        if (dispatch_boot_scene(bridge) != 0) {
            return -1;
        }
        if (bridge->boundary && bridge->boundary(bridge->boundary_context,bridge->state,1)) return -1;
    } else {
        if (kind < T64V_ORIGINAL_WORKER_POLL ||
            kind > T64V_ORIGINAL_WORKER_SUBMIT ||
            !bridge->external) {
            return -1;
        }
        bridge->report->external_calls[kind]++;
        if (bridge->external(
                bridge->external_context,
                kind,
                bridge->state,
                a0,
                a1,
                a2) != 0) {
            return -1;
        }
    }
    sync_to_worker(bridge->state, worker);
    return 0;
}

static int dispatch(
    T64VRom *rom,
    T64VBootWorkerM580 *state,
    uint32_t guest_sp,
    T64VBootWorkerHookM580 hook,
    void *context,
    T64VBootWorkerReportM580 *out, T64VBootDispatchM586 boundary, void *boundary_context,
    T64VBootModeBodyM601 mode_body,void *mode_context,int after_poll)
{
    T64VBootWorkerM580 next;
    T64VBootWorkerReportM580 report;
    T64VOriginalWorkerIteration worker;
    T64VBootBridgeM580 bridge;
    uint32_t worker_mask = 0U;
    T64VBoardBuffer regions[] = {
        {rom, sizeof *rom},
        {state, sizeof *state},
        {out, sizeof *out},
        {rom ? rom->cache : NULL, rom ? rom->cache_size : 0U}
    };

    if (!rom || !rom->file || !rom->fully_verified ||
        !state || !hook || !out ||
        !t64v_board_buffers_disjoint(
            regions, sizeof regions / sizeof regions[0])) {
        return T64V_ROM_ERR_PARAM;
    }
    next = *state;
    memset(&report, 0, sizeof report);
    report.dispatched_scene = -1;
    sync_to_worker(&next, &worker);
    bridge.rom = rom;
    bridge.state = &next;
    bridge.external = hook;
    bridge.external_context = context;
    bridge.report = &report;
    bridge.failed = 0;
    bridge.boundary=boundary;
    bridge.boundary_context=boundary_context;
    bridge.mode_body=mode_body;bridge.mode_context=mode_context;

    int rc;
    if(after_poll){
        rc=dispatch_boot_scene(&bridge);
        if(!rc)rc=boundary(boundary_context,&next,1);
        if(!rc){
            sync_to_worker(&next,&worker);
            rc=t64v_worker_finish_and_poll_m712(&worker,guest_sp,worker_bridge,&bridge,&worker_mask);
            sync_from_worker(&next,&worker);
        }
        if(!rc)rc=boundary(boundary_context,&next,0);
    }else{
        rc=t64v_original_scene_worker_iteration(&worker,guest_sp,worker_bridge,&bridge,&worker_mask);
        sync_from_worker(&next,&worker);
    }
    if(rc||bridge.failed)return bridge.failed?bridge.failed:T64V_ROM_ERR_PARAM;
    report.worker_mask = worker_mask;
    *state = next;
    *out = report;
    return 0;
}

int t64v_rom_boot_dispatch_m601(
    T64VRom *rom,
    T64VBootWorkerM580 *state,
    uint32_t guest_sp,
    T64VBootWorkerHookM580 hook,
    void *context,
    T64VBootWorkerReportM580 *out, T64VBootDispatchM586 boundary, void *boundary_context,
    T64VBootModeBodyM601 mode_body,void *mode_context)
{
    return dispatch(rom,state,guest_sp,hook,context,out,boundary,boundary_context,mode_body,mode_context,0);
}
int t64v_rom_boot_resume_m712(
    T64VRom *rom,
    T64VBootWorkerM580 *state,
    uint32_t guest_sp,
    T64VBootWorkerHookM580 hook,
    void *context,
    T64VBootWorkerReportM580 *out, T64VBootDispatchM586 boundary, void *boundary_context,
    T64VBootModeBodyM601 mode_body,void *mode_context)
{
    if(!boundary)return T64V_ROM_ERR_PARAM;
    return dispatch(rom,state,guest_sp,hook,context,out,boundary,boundary_context,mode_body,mode_context,1);
}
int t64v_rom_boot_dispatch_m586(T64VRom *rom,T64VBootWorkerM580 *state,uint32_t sp,
    T64VBootWorkerHookM580 hook,void *ctx,T64VBootWorkerReportM580 *out,
    T64VBootDispatchM586 boundary,void *boundary_context)
{
    return t64v_rom_boot_dispatch_m601(rom,state,sp,hook,ctx,out,boundary,boundary_context,NULL,NULL);
}
int t64v_rom_boot_worker_m580(T64VRom *rom,T64VBootWorkerM580 *state,uint32_t sp,
    T64VBootWorkerHookM580 hook,void *ctx,T64VBootWorkerReportM580 *out)
{
    return t64v_rom_boot_dispatch_m586(rom,state,sp,hook,ctx,out,NULL,NULL);
}
