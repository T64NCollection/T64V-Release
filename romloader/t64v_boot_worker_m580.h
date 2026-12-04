#ifndef T64V_BOOT_WORKER_M580_H
#define T64V_BOOT_WORKER_M580_H

#include "t64v_boot_leaves_m579.h"
#include "../src/recovered/scene_worker_iteration.h"

typedef struct {
    uint8_t scene[360];
    uint8_t pads[64];
    T64VBootGlobalsM579 globals;
    uint32_t output_pending;
    uint32_t auxiliary_busy;
    uint32_t scene_event;
    uint32_t worker_event;
    uint32_t dispatch_token;
    uint32_t frame_token;
} T64VBootWorkerM580;

typedef struct {
    uint32_t worker_mask;
    uint32_t input_flags;
    uint32_t input_counter_sum;
    int32_t dispatched_scene;
    uint32_t boot_leaf_calls;
    uint32_t transition_calls;
    uint32_t external_calls[6];
} T64VBootWorkerReportM580;

/*
 * POLL, EVENT, EMPTY and SUBMIT remain explicit caller-owned worker
 * services. DISPATCH is supplied by this adapter and is never sent to
 * the external hook. The callback receives the transaction-local state.
 */
typedef int (*T64VBootWorkerHookM580)(
    void *context,
    enum T64VOriginalWorkerCallback kind,
    T64VBootWorkerM580 *staged,
    uint32_t a0,
    uint32_t a1,
    uint32_t a2);

/*
 * One original worker iteration with the source phases 0 through 3
 * connected to M579's ROM-backed startup and title leaves. The M349
 * post-dispatch resource gate is retained, including pending=1 before
 * SUBMIT. Unsupported scene indices and callback errors roll back the
 * entire caller-owned state and report.
 */
int t64v_rom_boot_worker_m580(
    T64VRom *rom,
    T64VBootWorkerM580 *state,
    uint32_t guest_sp,
    T64VBootWorkerHookM580 hook,
    void *context,
    T64VBootWorkerReportM580 *out);

#endif
