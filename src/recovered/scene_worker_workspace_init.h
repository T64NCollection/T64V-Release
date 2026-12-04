#ifndef T64V_ORIGINAL_SCENE_WORKER_WORKSPACE_INIT_H
#define T64V_ORIGINAL_SCENE_WORKER_WORKSPACE_INIT_H
#include <stddef.h>
#include <stdint.h>
/* M352 source original N64 initialization tail 0x8001CFC4..0x8001D048:
 * two 0x25808-byte workspace allocations via external allocator
 * 0x80004FE8, publishing v0+8 to source globals 0x800444D0/D4.
 * Original source loops 0x12C00/4 = 19,200 iterations and writes
 * eight 0xFF bytes per iteration = 153,600 bytes in SECOND workspace
 * starting at +8. FIRST workspace remains untouched in this segment.
 * Both original external JALs 0x80018AC0 and 0x800127E4 are modeled
 * as NO change to observed bounded RAM; their true bodies remain
 * unimplemented and require separate recovery before integration.
 * Caller owns both memory arenas. Not an N64 heap implementation.
 */
#define T64V_ORIGINAL_WORKSPACE_ALLOC_BYTES 0x25808U
#define T64V_ORIGINAL_WORKSPACE_FILL_BYTES 0x25800U
typedef struct {
    uint32_t alloc_address[2];
    uint8_t *allocation[2];
    size_t allocation_capacity[2];
    uint32_t workspace_global[2];
} T64VOriginalSceneWorkspaceInit;
int t64v_original_scene_workspace_init(T64VOriginalSceneWorkspaceInit *state);
#endif
