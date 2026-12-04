#ifndef T64V_BOOT_EXCHANGE_M585_H
#define T64V_BOOT_EXCHANGE_M585_H
#include "t64v_boot_construct_m581.h"
#include "../src/recovered/scene_dispatch_composed.h"
/* Live exchange state separate from the immutable initial head snapshot.
 * Logical BE32 encoded words, plus original event history at 800469C8. */
typedef struct {
    uint32_t encoded_scene[90],previous_event;
} T64VBootExchangeM585;
int t64v_boot_exchange_init_m585(T64VBootExchangeM585 *,
    const T64VOriginalSceneInitHead *,uint32_t);
/* Consumer decodes all real graph buffers, clears original transient
 * record bytes, rolls event history and latches queued->active.
 * Producer encodes current scene and graph decoded buffers.
 * These are separate source boundaries, not a complete OS worker. */
int t64v_boot_consume_m585(T64VBootExchangeM585 *,
    T64VOriginalSceneNodeGraphInit *,T64VBootWorkerM580 *);
int t64v_boot_produce_m585(T64VBootExchangeM585 *,
    T64VOriginalSceneNodeGraphInit *,const T64VBootWorkerM580 *);
/* Export actual post-consume graph (real, not remapped addresses).
 * No new decode or encode; source call trace is reconstructed from
 * validated linked pointers. Caller must supply the matching live state. */
int t64v_boot_graph_snapshot_m605(const T64VBootExchangeM585 *,
    const T64VOriginalSceneNodeGraphInit *,const T64VBootWorkerM580 *,
    T64VOriginalSceneDispatchComposed *);
/* Restore both halves of each live node to its original guest allocation. */
int t64v_boot_import_graph_m712(T64VBootExchangeM585 *,T64VOriginalSceneNodeGraphInit *,
    const T64VOriginalSceneDispatchComposed *);
#endif
