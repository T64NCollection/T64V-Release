#ifndef T64V_BOOT_CONSTRUCT_M581_H
#define T64V_BOOT_CONSTRUCT_M581_H
#include "t64v_boot_worker_m580.h"
#include "../src/recovered/scene_worker_init_head.h"
#include "../src/recovered/scene_worker_resource_pairs.h"
#include "../src/recovered/scene_worker_node_graph_init.h"
#include "../src/recovered/scene_worker_workspace_init.h"
/* Explicit inputs from the not-yet-integrated original allocator,
 * context initializers, resource loader and RNG. Guest addresses are
 * virtual, not host pointers. Inputs remain owned by caller. */
typedef struct {
    const T64VOriginalSceneResourcePairs *resources;
    uint32_t node_address[4],first_random,node_random[4];
    uint32_t workspace_address[2];
    const uint8_t *workspace_initial[2]; /* exactly 0x25808 bytes each */
    T64VBootWorkerM580 initial_worker; /* explicit initial globals/pads */
} T64VBootPlanM581;
/* Persistent owner state; use heap/static allocation on Vita.
 * head preserves the source initial encoded scene (before context hooks).
 * graph is authoritative for post-node owner/root links. */
typedef struct {
    T64VOriginalSceneInitHead head;
    T64VOriginalSceneResourcePairs resources;
    T64VOriginalSceneNodeGraphInit graph;
    uint32_t workspace_global[2];
    uint8_t workspace[2][T64V_ORIGINAL_WORKSPACE_ALLOC_BYTES];
    T64VBootWorkerM580 worker;
} T64VBootRuntimeM581;
/* Composes bounded recovered stages in source order. The resource bytes
 * and random/allocator results are explicit fixtures/services, not
 * derived or fabricated here. No claim of complete original cold boot.
 * On failure output is unchanged; callback effects outside staged state
 * and ROM read counters are not rolled back. */
int t64v_rom_boot_construct_m581(T64VRom *,const T64VBootPlanM581 *,
    T64VOriginalInitHook,void *,T64VBootRuntimeM581 *);
#endif
