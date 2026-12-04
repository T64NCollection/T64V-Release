#include "t64v_multi_winner_m506.h"
#include "t64v_old_resource_internal.h"
#include "t64v_board_buffers_internal.h"
#include "t64v_board_active_normal_internal.h"
#include <stdlib.h>
#include <string.h>
#define H(b,o) t64v_read_be16((b)+(o))
#define W(b,o,v) t64v_write_be16((b)+(o),(int16_t)(uint16_t)(v))
int t64v_original_multi_winner_m506(T64VOriginalSetupStateM468 *s,
    T64VOriginalUpdateHandlerEntry *e,T64VBoardCreateSlotM472 *slot,
    const T64VMultiInteractionM504 *interaction,T64VBoardStartResourceM483 *resource,
    T64VMultiWinnerM506 *out)
{
    if(!s || !e || !slot || !interaction || !resource || !out)return -1;
    const T64VBoardBuffer r[]={{s,sizeof(*s)},{e,sizeof(*e)},{slot,sizeof(*slot)},
        {interaction,sizeof(*interaction)},{resource,sizeof(*resource)},{out,sizeof(*out)}};
    if(!t64v_board_buffers_disjoint(r,sizeof(r)/sizeof(r[0])))return -1;
    unsigned mask=(uint16_t)H(s->scene,64),dead=(uint16_t)H(s->scene,66),survivors=mask^dead;
    unsigned count=0,active=0,eliminated=0;
    if(interaction->branch!=2 || interaction->stop_pc!=0x80014098U ||
       interaction->call_a0!=1 || interaction->call_ra!=0x800153B0U ||
       interaction->call_sp!=e->source_parent_sp_after_alloc || e->source_stop_pc!=interaction->stop_pc ||
       e->parent.source_selected_pc!=0x800151B0U || (e->parent.source_after_jal_register_a0&0x1000U) ||
       H(s->scene,28)!=3 || H(s->scene,30)!=3 || H(s->scene,70)!=0 ||
       H(s->scene,20)!=H(s->scene,24) || mask>15U || (dead&~mask) ||
       (survivors&(survivors-1U)) || H(s->scene,4)<2 || H(s->scene,4)>4 ||
       slot->index!=4 || slot->stop_pc!=0x80012DB4U ||
       memcmp(s->scene,e->parent.source_scene_be64,64))return -1;
    for(unsigned i=0;i<4;i++){
        const uint8_t *b=slot->boards[i];
        uint32_t p=e->parent.source_player_addresses[i];
        if(p<0x80000000U || p>0x80800000U-2304U || (p&3U) ||
           H(b,0x312)!=(int16_t)i || b[0x314]!=e->parent.controller.player_status4[i] ||
           memcmp(b+0x320,e->parent.controller.player_words_be4[i],4))return -1;
        for(unsigned j=0;j<i;j++){uint32_t a=e->parent.source_player_addresses[j];if(p<a+2304U && a<p+2304U)return -1;}
        if(b[0x314]){count++;active|=1U<<i;if(b[0x32a])eliminated|=1U<<i;}
    }
    if(active!=mask || eliminated!=dead || count!=slot->active_ordinal || count!=(unsigned)H(s->scene,4))return -1;
    T64VBoardStartResourceM483 a=*resource;T64VBoardStartResourceReportM483 audio={0};
    if(t64v_original_old_resource_internal(&a,&audio))return -1;
    /* No later failure after all checks. 14098(a0=1),1434C,147E0. */
    unsigned first=4;
    for(unsigned i=0;i<4;i++){
        uint8_t *b=slot->boards[i];
        if(b[0x314]){
            if(!b[0x32a])W(b,0x308,1);
            if(H(b,0x308)==1){
                W(b,0x2fe,(uint16_t)H(b,0x2fe)+1U);
                if(H(b,0x2fe)>=3){W(b,0x30c,60);W(b,0x30a,1);}
            }
            if(first==4 && H(b,0x2fe)>=3)first=i;
        }
        W(b,0x324,0);
    }
    W(s->scene,30,4);W(s->scene,32,7);W(s->scene,8,240);W(s->scene,62,first);
    s->event|=0x100U;memcpy(e->parent.source_scene_be64,s->scene,64);
    e->source_stop_pc=0x80015580U;*resource=a;
    *out=(T64VMultiWinnerM506){0x80015580U,survivors,first,audio.branch};return 0;
}
int t64v_rom_multi_end_frame_m506(T64VRom *rom,const T64VBoardCreateLayoutM474 *layout,
    const T64VMultiStackM505 *stack,const uint8_t pads[64],T64VMultiFrameM505 *frame,
    T64VBoardStartResourceM483 *resource,T64VMultiEndReportM506 *out)
{
    if(!rom || !layout || !stack || !pads || !frame || !resource || !out)return -1;
    const T64VBoardBuffer r[]={{rom,sizeof(*rom)},{rom->cache,rom->cache_size},{layout,sizeof(*layout)},
        {stack,sizeof(*stack)},{pads,64},{frame,sizeof(*frame)},{resource,sizeof(*resource)},{out,sizeof(*out)}};
    if(!t64v_board_buffers_disjoint(r,sizeof(r)/sizeof(r[0])) ||
       frame->entry.source_handler_caller_ra!=0x80020570U)return -1;
    T64VMultiFrameM505 *n=malloc(sizeof(*n));if(!n)return -1;*n=*frame;
    T64VBoardStartResourceM483 a=*resource;T64VMultiEndReportM506 report={0};
    T64VActiveSweepM496 sweep;T64VBoardStartTailM480 tail={.event_filter=n->worker.event_history};
    T64VBoardStartEventsM481 events;T64VBoardStartProducerM482 producer;
    report.frame.stack_after_interaction=(T64VMultiScratchM504){stack->saved_a0,stack->saved_t4,0x800469C4U};
    int rc=t64v_rom_score_sweep_m502(rom,&n->setup,&n->entry,&n->slot,layout,&n->worker,&n->audio,&sweep);
    if(rc)goto done;
    rc=t64v_original_multi_interaction_m504(&n->setup,&n->entry,&n->slot,&sweep,&report.frame.stack_after_interaction,&report.frame.interaction);
    if(rc)goto done;
    rc=t64v_original_multi_winner_m506(&n->setup,&n->entry,&n->slot,&report.frame.interaction,&a,&report.winner);
    if(rc)goto done;
    rc=t64v_rom_multi_winner_return_m506(rom,&n->setup,&n->entry,&n->slot,&report.winner,&n->finish);if(rc)goto done;
    rc=t64v_original_board_start_tail_m480(&n->setup,&n->entry,&n->finish,&tail);if(rc)goto done;
    report.frame.filtered_event=tail.event_after;
    rc=t64v_rom_board_start_events_m481(rom,&n->setup,&n->entry,&tail,&n->audio,&events);if(rc)goto done;
    rc=t64v_original_board_start_producer_m482(&n->setup,&n->entry,&n->slot,&events,&n->graph,&producer);if(rc)goto done;
    memcpy(n->setup.input,pads,64);
    rc=t64v_rom_board_next_worker_m485(rom,&n->setup,&n->entry,&n->slot,&producer,&n->graph,&n->worker);if(rc)goto done;
    if(n->worker.stop_pc!=0x800153F4U){rc=-1;goto done;}
    *frame=*n;*resource=a;*out=report;
done:
    free(n);return rc;
}
#undef H
#undef W
