#ifndef T64V_ORIGINAL_SCENE_DISPATCH_LINKED_PREFIX_H
#define T64V_ORIGINAL_SCENE_DISPATCH_LINKED_PREFIX_H
#include <stdint.h>
#define T64V_ORIGINAL_SCENE_PREFIX_MAX_NODES 12U
#define T64V_ORIGINAL_SCENE_PREFIX_MAX_EVENTS 13U
/* Virtual original N64 source 0x8001F554..0x8001F5B0, NOT hardware. */
typedef struct {
    uint32_t address;     /* source's node pointer, at +4/+8/+12 */
    uint32_t next;        /* original +4, may be changed by callback */
    uint32_t argument1;   /* original +8 */
    uint32_t argument0;   /* original +12 */
    uint32_t callback_override_next;
    uint32_t callback_new_next;
} T64VOriginalSceneLinkedNode;
typedef struct {
    uint32_t call_pc;
    uint32_t argument0,argument1,argument2;
} T64VOriginalSceneLinkedCall;
typedef struct {
    uint32_t global_owner_address;   /* source N64 global 0x800DE800 */
    uint32_t owner_root;             /* 32-bit pointer from owner +4 */
    uint32_t callback_override_root; /* external original 0x8000CFD0 */
    uint32_t callback_new_root;
    uint32_t node_count;
    T64VOriginalSceneLinkedNode nodes[T64V_ORIGINAL_SCENE_PREFIX_MAX_NODES];
    uint32_t call_count;
    T64VOriginalSceneLinkedCall calls[T64V_ORIGINAL_SCENE_PREFIX_MAX_EVENTS];
} T64VOriginalSceneLinkedPrefix;
int t64v_original_scene_dispatch_linked_prefix(T64VOriginalSceneLinkedPrefix *state);
#endif
