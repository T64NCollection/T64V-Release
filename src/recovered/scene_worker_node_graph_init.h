#ifndef T64V_ORIGINAL_SCENE_WORKER_NODE_GRAPH_INIT_H
#define T64V_ORIGINAL_SCENE_WORKER_NODE_GRAPH_INIT_H
#include <stdint.h>
/* M351: original source 0x8001CEC0..0x8001CFC0, owner-ROM N64
 * four-node allocation/init segment. Requires FOUR caller-owned
 * 4600-byte virtual N64 allocations; allocator at 0x80004FE8,
 * random 0x8002A9E0, memset 0x80039F40 remain EXTERNAL and the
 * caller provides their exactly controlled returns.
 * The authentic original M347 encoder 0x8000CEC0 (2292 bytes) is
 * used; original four-node graph and 0x800DEB88 table are updated.
 * Nintendo heap allocator, random generator and game scheduler
 * are NOT recovered by this component. No Vita allocation occurs.
 */
#define T64V_ORIGINAL_SCENE_NODE_COUNT 4U
#define T64V_ORIGINAL_SCENE_NODE_BYTES 4600U
#define T64V_ORIGINAL_SCENE_NODE_DATA_BYTES 2292U
typedef struct {
    /* Original first random 0x8002A9E0 result v1 &3, next four
     * random results v1 &1 in process (not allocation) order. */
    uint32_t first_random;
    uint32_t node_random[4];
    uint32_t block_address[4]; /* allocator return order */
    uint8_t block[4][T64V_ORIGINAL_SCENE_NODE_BYTES];
    uint32_t owner_global; /* 0x800DE800 -> owner 0x800DEBA8 */
    uint32_t root_global;  /* 0x800DE804 -> root 0x800DEBB0 */
    uint32_t owner_next;   /* *(owner+4) */
    uint32_t root_previous;/* *(root+0) */
    uint32_t source_table[4]; /* original 0x800DEB88 + 4*i */
} T64VOriginalSceneNodeGraphInit;
/* Failure (misaligned/overlap/invalid source graph) preserves FULL
 * caller state. Native pointer validity is tighter than original
 * unchecked MIPS allocator; no physical N64 RAM dereferences. */
int t64v_original_scene_node_graph_init(
    T64VOriginalSceneNodeGraphInit *state);
#endif
