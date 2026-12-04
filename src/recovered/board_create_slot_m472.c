#include "board_create_slot_m472.h"
#include <string.h>
static int overlaps(const void *a,size_t an,const void *b,size_t bn)
{
    uintptr_t x=(uintptr_t)a,y=(uintptr_t)b;
    return an>UINTPTR_MAX-x || bn>UINTPTR_MAX-y ||
           (an && bn && x<y+bn && y<x+an);
}
int t64v_original_board_create_slot_m472(
    const T64VOriginalSetupStateM468 *setup,
    const T64VOriginalUpdateHandlerEntry *entry,
    const T64VBoardCreatePrefixM471 *prefix,
    T64VBoardCreateSlotM472 *slot,
    const uint8_t *saved,size_t saved_bytes)
{
    uint8_t board[T64V_MARKED_ROWS_BOARD_BYTES];
    uint32_t i,j,index,active,mask,shift,ptr;
    if(!setup || !entry || !prefix || !slot ||
       (!saved && saved_bytes) ||
       overlaps(slot,sizeof(*slot),setup,sizeof(*setup)) ||
       overlaps(slot,sizeof(*slot),entry,sizeof(*entry)) ||
       overlaps(slot,sizeof(*slot),prefix,sizeof(*prefix)) ||
       overlaps(slot,sizeof(*slot),saved,saved_bytes))return -1;
    /* The first active board consumes the display reset flag before the next slot. */
    if(entry->source_stop_pc!=0x80012AE4U ||
       prefix->stop_pc!=0x80012AE4U || prefix->shared_random>65535U ||
       prefix->global_word>1U || slot->stop_pc!=0x80012AE4U ||
       slot->index>=4U || slot->active_ordinal>slot->index ||
       memcmp(setup->scene,entry->parent.source_scene_be64,64U)!=0 ||
       setup->scene[4]!=0U || setup->scene[5]>4U ||
       prefix->layout_pointer!=prefix->layout_table[setup->scene[5]&3U] ||
       !prefix->layout_pointer || (prefix->layout_pointer&1U))return -1;
    for(i=0;i<4U;i++) {
        ptr=entry->parent.source_player_addresses[i];
        if(!ptr || (ptr&3U) || ptr>UINT32_MAX-T64V_MARKED_ROWS_BOARD_BYTES)return -1;
        for(j=0;j<i;j++) {
            uint32_t prev=entry->parent.source_player_addresses[j];
            if(ptr<prev+T64V_MARKED_ROWS_BOARD_BYTES &&
               prev<ptr+T64V_MARKED_ROWS_BOARD_BYTES)return -1;
        }
    }
    index=slot->index;
    memcpy(board,slot->boards[index],sizeof(board));
    shift=t64v_read_be16(board+0x312U)&31U;
    mask=(uint32_t)(int32_t)(int16_t)t64v_read_be16(setup->scene+64U);
    active=(mask&(UINT32_C(1)<<shift))!=0U;
    board[0x314U]=(uint8_t)active;
    /* Original S0 loaded even for inactive boards; layout and seed
     * registers are assigned only on the active path. */
    if(active) {
        if(t64v_original_scoreboard_scene_start_m411(board,setup->scene,
            sizeof(setup->scene),saved,saved_bytes)!=0)return -1;
        slot->layout_record=prefix->layout_pointer+4U*slot->active_ordinal;
        slot->scratch_record=UINT32_C(0x8004E470)+44U*index;
        slot->inverse_seed=~prefix->shared_random;
        slot->stop_pc=0x80012B90U;
    } else {
        slot->index=index+1U;
        slot->stop_pc=slot->index==4U?0x80012DB4U:0x80012AE4U;
    }
    slot->current_board=entry->parent.source_player_addresses[index];
    memcpy(slot->boards[index],board,sizeof(board));
    return 0;
}
