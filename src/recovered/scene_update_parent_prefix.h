#ifndef T64V_ORIGINAL_SCENE_UPDATE_PARENT_PREFIX_H
#define T64V_ORIGINAL_SCENE_UPDATE_PARENT_PREFIX_H
#include "scene_update_controller_copy.h"
#include <stdint.h>
/* Original Japanese N64 ROM 0x800150C0..0x800150E8 inclusive,
 * including ACTUAL original JAL0x80013A90 four-controller native body.
 * End at EITHER original 0x800150EC or 0x80015558 successor PC,
 * and DO NOT claim to implement downstream original UPDATE code.
 * Player pointers are caller-owned live original RAM 0x800DEB88..94
 * and must be four distinct, aligned, valid original memory records. */
typedef struct {
    T64VOriginalUpdateControllerCopy controller;
    uint8_t source_scene_be64[64]; /* original 0x800DEA20..5F */
    uint32_t source_player_addresses[4]; /* live original pointers */
    uint32_t source_after_jal_register_a0;
    uint32_t source_next_pc; /* original first branch successor */
    uint32_t source_table_targets12[12]; /* original authenticated ROM-backed
                                            live table 0x8004AFF4, not embedded */
    uint32_t source_selected_pc; /* after actual JR-selected table successor */
} T64VOriginalSceneUpdateParentPrefix;
int t64v_original_scene_update_parent_prefix(
    T64VOriginalSceneUpdateParentPrefix *s);
/* Source first JAL + original 0x800150EC..0x80015100 SLL/LUI/ADDU/
 * LW original 12-table indexed pointer JR+delay; returns authentic
 * destination but DOES NOT execute that downstream code body. */
int t64v_original_scene_update_parent_through_table(
    T64VOriginalSceneUpdateParentPrefix *s);
#endif
