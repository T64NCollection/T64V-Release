#ifndef T64V_ORIGINAL_SCENE_DISPATCH_COMPOSED_H
#define T64V_ORIGINAL_SCENE_DISPATCH_COMPOSED_H
#include <stdint.h>
#include "scene_dispatch_linked_prefix.h"
#include "scene_dispatch_prelude.h"
#define T64V_ORIGINAL_SCENE_COMPOSED_NODES 4U
/* Four data-bearing 2292B node buffers PLUS one original list sentinel. */
#define T64V_ORIGINAL_SCENE_COMPOSED_LINK_ENTRIES 5U
#define T64V_ORIGINAL_SCENE_COMPOSED_FIRST_WORDS 90U
#define T64V_ORIGINAL_SCENE_COMPOSED_LINK_WORDS 573U
#define T64V_ORIGINAL_SCENE_COMPOSED_LINK_SRC UINT32_C(0x80600000)
#define T64V_ORIGINAL_SCENE_COMPOSED_LINK_DST UINT32_C(0x80500000)
#define T64V_ORIGINAL_SCENE_COMPOSED_NODE_STRIDE UINT32_C(0x4000)
/* One original N64 source 0x8001F554..0x8001F62C composition.
 * The externally called original 0x8001CCB0 remains explicitly controlled.
 * Caller supplies virtual N64 BE32 words and disjoint node buffers;
 * original timestamps and physical N64 OS worker frequency UNKNOWN. */
typedef struct {
    T64VOriginalSceneLinkedPrefix linked;
    T64VOriginalSceneDispatchPrelude state;
    uint32_t scene_input[T64V_ORIGINAL_SCENE_COMPOSED_FIRST_WORDS];
    uint32_t scene_output[T64V_ORIGINAL_SCENE_COMPOSED_FIRST_WORDS];
    uint32_t node_input[T64V_ORIGINAL_SCENE_COMPOSED_NODES][T64V_ORIGINAL_SCENE_COMPOSED_LINK_WORDS];
    uint32_t node_output[T64V_ORIGINAL_SCENE_COMPOSED_NODES][T64V_ORIGINAL_SCENE_COMPOSED_LINK_WORDS];
} T64VOriginalSceneDispatchComposed;
int t64v_original_scene_dispatch_composed(T64VOriginalSceneDispatchComposed *state);
#endif
