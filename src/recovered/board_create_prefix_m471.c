#include "board_create_prefix_m471.h"
#include "scene_active_player_count_m387.h"
#include "rng.h"
#include <string.h>
static int overlaps(const void *a,size_t an,const void *b,size_t bn)
{
    uintptr_t x=(uintptr_t)a,y=(uintptr_t)b;
    return an>UINTPTR_MAX-x || bn>UINTPTR_MAX-y ||
           (x<y+bn && y<x+an);
}
int t64v_original_board_create_prefix_m471(
    T64VOriginalSetupStateM468 *setup,
    T64VOriginalUpdateHandlerEntry *entry,
    T64VBoardCreatePrefixM471 *board)
{
    T64VBoardCreatePrefixM471 n;
    uint8_t scene[360];
    unsigned i;
    if(!setup || !entry || !board ||
       overlaps(setup,sizeof(*setup),entry,sizeof(*entry)) ||
       overlaps(setup,sizeof(*setup),board,sizeof(*board)) ||
       overlaps(entry,sizeof(*entry),board,sizeof(*board)))return -1;
    if(entry->source_stop_pc!=0x80015104U ||
       entry->parent.source_selected_pc!=0x80015104U ||
       entry->source_parent_live_s0!=0x800DEA20U ||
       entry->source_parent_sp_after_alloc<96U ||
       (entry->source_parent_sp_after_alloc&7U)!=0U ||
       setup->scene[30]!=0U || setup->scene[31]!=0U ||
       memcmp(setup->scene,entry->parent.source_scene_be64,64U)!=0)
        return -1;
    for(i=0;i<4U;i++)
        if(!board->layout_table[i] || (board->layout_table[i]&1U))return -1;
    n=*board;
    memcpy(scene,setup->scene,sizeof(scene));
    n.global_word=1U;
    if(t64v_original_scene_active_count_fragment_m387(scene,sizeof(scene)))return -1;
    n.layout_pointer=n.layout_table[scene[5]&3U];
    n.shared_random=t64v_rng_next_u16(&n.global_seed);
    n.board_frame_sp=entry->source_parent_sp_after_alloc-96U;
    n.board_saved_ra=0x8001510CU;
    n.stop_pc=0x80012AE4U;
    memcpy(setup->scene,scene,sizeof(scene));
    memcpy(entry->parent.source_scene_be64,scene,64U);
    entry->source_stop_pc=n.stop_pc;
    *board=n;
    return 0;
}
