#include "board_create_return_m478.h"
#include <string.h>
static int overlap(const void *a,size_t an,const void *b,size_t bn)
{
    uintptr_t x=(uintptr_t)a,y=(uintptr_t)b;
    return an>UINTPTR_MAX-x || bn>UINTPTR_MAX-y ||
        (x<y+bn && y<x+an);
}
int t64v_original_board_create_return_m478(
    T64VOriginalSetupStateM468 *setup,T64VOriginalUpdateHandlerEntry *entry,
    const T64VBoardCreatePrefixM471 *prefix,const T64VBoardCreateSlotM472 *slot)
{
    uint8_t scene[360];
    unsigned count;
    if(!setup || !entry || !prefix || !slot ||
       overlap(setup,sizeof(*setup),entry,sizeof(*entry)) ||
       overlap(setup,sizeof(*setup),prefix,sizeof(*prefix)) ||
       overlap(setup,sizeof(*setup),slot,sizeof(*slot)) ||
       overlap(entry,sizeof(*entry),prefix,sizeof(*prefix)) ||
       overlap(entry,sizeof(*entry),slot,sizeof(*slot)) ||
       overlap(prefix,sizeof(*prefix),slot,sizeof(*slot)))return -1;
    count=setup->scene[5];
    if(setup->scene[4]!=0U || count>4U ||
       entry->source_stop_pc!=0x80012AE4U ||
       entry->parent.source_selected_pc!=0x80015104U ||
       entry->source_parent_live_s0!=0x800DEA20U ||
       prefix->stop_pc!=0x80012AE4U ||
       prefix->board_saved_ra!=0x8001510CU ||
       !prefix->board_frame_sp || (prefix->board_frame_sp&7U) ||
       prefix->board_frame_sp>UINT32_MAX-96U ||
       prefix->board_frame_sp+96U!=entry->source_parent_sp_after_alloc ||
       slot->stop_pc!=0x80012DB4U || slot->index!=4U ||
       slot->active_ordinal!=count ||
       slot->current_board!=entry->parent.source_player_addresses[3] ||
       !slot->current_board ||
       prefix->global_word!=(count?0U:1U) ||
       t64v_read_be16(setup->scene+30U)!=0 ||
       memcmp(setup->scene,entry->parent.source_scene_be64,64U)!=0)return -1;
    memcpy(scene,setup->scene,sizeof(scene));
    /* Real return restores parent S0 and SP via JR delay slot.
     * Case-zero writes at 15118..1512C (including branch delay). */
    t64v_write_be16(scene+70U,1);
    t64v_write_be16(scene+30U,2);
    t64v_write_be16(scene+66U,0);
    t64v_write_be16(scene+34U,-1);
    t64v_write_be16(scene+36U,0);
    /* Original case zero bypasses 15538..15550 entirely. */
    if(t64v_read_be16(scene+20U)!=t64v_read_be16(scene+24U) && count>=2U) {
        t64v_write_be16(scene+64U,0);
        t64v_write_be16(scene+62U,0);
    }
    memcpy(setup->scene,scene,sizeof(scene));
    memcpy(entry->parent.source_scene_be64,scene,64U);
    entry->source_stop_pc=0x80015580U;
    return 0;
}
