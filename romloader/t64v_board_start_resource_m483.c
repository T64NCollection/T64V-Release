#include "t64v_board_start_resource_m483.h"
#include "t64v_old_resource_internal.h"
#include "t64v_board_buffers_internal.h"
#include <string.h>
int t64v_original_old_resource_internal(T64VBoardStartResourceM483 *audio,
    T64VBoardStartResourceReportM483 *r)
{
    T64VBoardStartResourceM483 a;
    r->branch=1U;r->return_v0=UINT32_MAX;
    a=*audio;
    if(a.phase==1U){
        /* Original 8002B310 is a single LW +2C in JR delay slot. */
        if(a.object_address<0x80000000U || a.object_address>0x80800000U-52U ||
           (a.object_address&3U))return -1;
        r->return_v0=t64v_read_be32(a.object+44);r->branch=2U;
        if(r->return_v0){
            if(a.selected_index>=14U)return -1;
            a.resource=a.table[a.selected_index];
            /* Original 8002B320 returns signed LH +32 in JR delay. */
            a.value=t64v_read_be16(a.object+50);
            r->return_v0=(uint32_t)(int32_t)a.value;
            a.countdown=16;a.phase=2;r->branch=3U;
        }
    }
    *audio=a;return 0;
}

int t64v_original_board_start_resource_m483(
    const T64VOriginalSetupStateM468 *setup,T64VOriginalUpdateHandlerEntry *entry,
    T64VBoardStartEventsM481 *events,T64VBoardStartResourceM483 *audio,
    T64VBoardStartResourceReportM483 *out)
{
    T64VBoardStartResourceM483 a;
    T64VBoardStartResourceReportM483 r={0x800203D4U,1U,UINT32_MAX};
    int16_t phase,previous;
    if(!setup || !entry || !events || !audio || !out)return -1;
    const T64VBoardBuffer regions[]={{setup,sizeof(*setup)},{entry,sizeof(*entry)},
        {events,sizeof(*events)},{audio,sizeof(*audio)},{out,sizeof(*out)}};
    if(!t64v_board_buffers_disjoint(regions,sizeof(regions)/sizeof(regions[0])))return -1;
    phase=t64v_read_be16(setup->scene+20);
    previous=t64v_read_be16(setup->scene+18);
    if((phase!=5 && phase!=7 && phase!=9) || previous!=phase+1 ||
       entry->parent.source_selected_pc!=0x80015104U ||
       entry->source_stop_pc!=0x800203B8U || events->stop_pc!=0x800203B8U ||
       events->old_mapping!=13 || events->new_mapping!=-1 ||
       entry->source_handler_entry_sp<24U || (entry->source_handler_entry_sp&7U) ||
       memcmp(setup->scene,entry->parent.source_scene_be64,64))return -1;
    a=*audio;
    if(t64v_original_old_resource_internal(&a,&r))return -1;
    /* 203BC saves the original new mapping (-1); 203C0 reloads it,
     * 203C4 branches around 258D0. No new-resource loader executed. */
    *audio=a;*out=r;events->stop_pc=r.stop_pc;entry->source_stop_pc=r.stop_pc;
    return 0;
}
