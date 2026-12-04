#include "scene_update_parent_prefix.h"
#include <stdint.h>
int t64v_original_scene_update_parent_prefix(
        T64VOriginalSceneUpdateParentPrefix *s) {
    T64VOriginalSceneUpdateParentPrefix n;
    uint16_t original_field;
    unsigned i,j;
    if(!s)return -1;
    /* The original Nintendo source dereferences all four pointer
     * globals. Refuse unsupported aliases and impossible NULL pointers
     * atomically instead of guessing Nintendo invalid-RAM behavior. */
    for(i=0U;i<4U;i++) {
        if(!s->source_player_addresses[i] ||
           (s->source_player_addresses[i]&3U)!=0U)return -1;
        for(j=0U;j<i;j++) {
            if(s->source_player_addresses[i]==s->source_player_addresses[j])return -1;
        }
    }
    n=*s;
    /* Original parent0x800150CC JAL0x80013A90, actual recovered M93
     * source function modifies live four player records and V1. */
    if(t64v_original_scene_update_controller_copy(&n.controller)!=0)return -1;
    /* Original parent0x800150D4 signed LH source scene+0x1E;
     * 0x800150E8 stores identical low16 value to scene+0x1C
     * in original 0x800150E4 BEQ delay slot on BOTH branches. */
    original_field=(uint16_t)(((uint16_t)n.source_scene_be64[30]<<8)|
                            n.source_scene_be64[31]);
    n.source_scene_be64[28]=(uint8_t)(original_field>>8);
    n.source_scene_be64[29]=(uint8_t)original_field;
    /* Original nested helper's JR RA DELAY SLOT at 0x80013BC8
     * COPIES V1 -> V0, overwriting its earlier fourth-player pointer.
     * Parent 0x800150D8 copies that real source return V0 into a0.
     * Independent single-helper M93 test covered V1 and RAM only;
     * full parent+callee original MIPS execution exposed this detail. */
    n.source_after_jal_register_a0=n.controller.source_return_v1;
    /* Original parent0x800150DC ANDI0xFFFF, 0x800150E0 SLTIU12,
     * 0x800150E4 BEQZ branch to epilogue or jump-table prefix. */
    n.source_next_pc=(original_field<12U) ?
        UINT32_C(0x800150EC) : UINT32_C(0x80015558);
    *s=n;
    return 0;
}

int t64v_original_scene_update_parent_through_table(
        T64VOriginalSceneUpdateParentPrefix *s) {
    T64VOriginalSceneUpdateParentPrefix n;
    uint16_t source_index;
    uint32_t next;
    unsigned i;
    if(!s)return -1;
    n=*s;
    /* The source jump table lives in authenticated owner ROM / original
     * RAM. Enforce only alignment and the observed original UPDATE body
     * address range, never assume Nintendo ROM pointer constants in C. */
    for(i=0U;i<12U;i++) {
        next=n.source_table_targets12[i];
        if((next&3U)!=0U || next<UINT32_C(0x80015104) ||
           next>UINT32_C(0x80015528))return -1;
    }
    if(t64v_original_scene_update_parent_prefix(&n)!=0)return -1;
    if(n.source_next_pc==UINT32_C(0x800150EC)) {
        source_index=(uint16_t)(((uint16_t)n.source_scene_be64[30]<<8)|
                                 n.source_scene_be64[31]);
        if(source_index>=12U)return -1;
        /* Original N64 source 0x800150EC SLL index*4,
         * 0x800150F0 LUI table high, 0x800150F4 ADDU,
         * 0x800150F8 LW owner table pointer, and
         * 0x800150FC JR with 0x80015100 delay NOP. */
        n.source_selected_pc=n.source_table_targets12[source_index];
    } else if(n.source_next_pc==UINT32_C(0x80015558)) {
        n.source_selected_pc=UINT32_C(0x80015558);
    } else return -1;
    *s=n;
    return 0;
}
