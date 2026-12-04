#ifndef T64V_ORIGINAL_SCENE_UPDATE_LEAF_OPS_H
#define T64V_ORIGINAL_SCENE_UPDATE_LEAF_OPS_H
#include <stdint.h>
/* Three independent ORIGINAL N64 source JAL-free leaf functions from
 * the 0x800150C0 UPDATE, isolated with original owner ROM parity.
 * Scene bytes are full original 0x800DEA20..0x800DEA5F BE RAM.
 * Four independently valid original per-player record pointers from
 * 0x800DEB88..94 are represented by caller-owned status/pair slots.
 * Aliasing or corrupt original global player pointers is not modelled.
 * This is NOT the full Nintendo UPDATE source implementation. */
typedef struct {
    uint8_t scene_be64[64];
    uint8_t player_status315[4];
    uint8_t player_pair32a32b[4][2];
} T64VOriginalSceneUpdateLeafState;
/* Original 0x80013A34..0x80013A8C: raw internal scene5/7/9 ->
 * original desired6/8/10, reset scene+0x2C and wait1800 at +0x08. */
int t64v_original_update_scene579_target(T64VOriginalSceneUpdateLeafState *s);
/* Original 0x80014380..0x800143B0: four player status +0x315 SB0. */
int t64v_original_update_status315_clear(T64VOriginalSceneUpdateLeafState *s);
/* Original 0x80013C7C..0x80013CBC: four record bytes +0x32A -> +0x32B. */
int t64v_original_update_copy32a32b(T64VOriginalSceneUpdateLeafState *s);
#endif
