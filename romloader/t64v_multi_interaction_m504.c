#include "t64v_multi_interaction_m504.h"
#include "t64v_board_buffers_internal.h"
#include <stdlib.h>
#include <string.h>
#define H(b,o) t64v_read_be16((b)+(o))
#define W(b,o,v) t64v_write_be16((b)+(o),(int16_t)(uint16_t)(v))
static int eligible(const uint8_t *b)
{
    return b[0x314] && !b[0x32a] && H(b,0x324);
}
int t64v_original_multi_interaction_m504(
    T64VOriginalSetupStateM468 *setup,T64VOriginalUpdateHandlerEntry *entry,
    T64VBoardCreateSlotM472 *slot,const T64VActiveSweepM496 *sweep,
    T64VMultiScratchM504 *scratch,T64VMultiInteractionM504 *out)
{
    T64VBoardCreateSlotM472 *q;T64VMultiInteractionM504 r={0};
    T64VMultiScratchM504 live;uint32_t event,mask,active=0;unsigned i,j;
    int mode,count,rc=-1;
    if(!setup || !entry || !slot || !sweep || !scratch || !out)return -1;
    const T64VBoardBuffer regions[]={{setup,sizeof(*setup)},{entry,sizeof(*entry)},
        {slot,sizeof(*slot)},{sweep,sizeof(*sweep)},{scratch,sizeof(*scratch)},{out,sizeof(*out)}};
    if(!t64v_board_buffers_disjoint(regions,sizeof(regions)/sizeof(regions[0])))return -1;
    count=H(setup->scene,4);mode=count&3;
    mask=(uint32_t)((int32_t)H(setup->scene,64)^(int32_t)H(setup->scene,66));
    if(count<2 || count>4 || sweep->branch!=1 || sweep->stop_pc!=0x80014CC0U ||
       entry->source_stop_pc!=sweep->stop_pc || entry->parent.source_selected_pc!=0x800151B0U ||
       sweep->call_a0!=mask || sweep->call_ra!=0x80015220U ||
       sweep->call_sp!=entry->source_parent_sp_after_alloc || sweep->call_sp<56U ||
       sweep->saved_flags!=entry->parent.source_after_jal_register_a0 || (sweep->saved_flags&0x1000U) ||
       H(setup->scene,28)!=3 || H(setup->scene,30)!=3 || H(setup->scene,70)!=0 ||
       slot->index!=4 || slot->stop_pc!=0x80012DB4U ||
       memcmp(setup->scene,entry->parent.source_scene_be64,64))return -1;
    for(i=0;i<4;i++){
        uint32_t p=entry->parent.source_player_addresses[i];
        if(p<0x80000000U || p>0x80800000U-2304U || (p&3U) ||
           H(slot->boards[i],0x312)!=(int16_t)i ||
           slot->boards[i][0x314]!=entry->parent.controller.player_status4[i] ||
           memcmp(slot->boards[i]+0x320,entry->parent.controller.player_words_be4[i],4))return -1;
        for(j=0;j<i;j++){
            uint32_t a=entry->parent.source_player_addresses[j];
            if(p<a+2304U && a<p+2304U)return -1;
        }
        if(slot->boards[i][0x314])active|=1U<<i;
    }
    if(active!=sweep->completed_mask || count!=(int)sweep->completed_count ||
       count!=(int)slot->active_ordinal || (mask&~15U) || (mask&~active))return -1;
    unsigned n=0;for(i=0;i<4;i++)n+=(active>>i)&1U;
    if(n!=(unsigned)count)return -1;
    q=malloc(sizeof(*q));if(!q)return -1;*q=*slot;live=*scratch;event=setup->event;
    for(i=0;i<4;i++){
        uint8_t *b=q->boards[i];int32_t amount=H(b,0x300);
        uint16_t pressed=(uint16_t)H(b,0x322);
        uint32_t other=~(1U<<i);
        if(!eligible(b))continue;
        if(amount && (pressed&0x2bU)){
            if(!(other&mask)){event|=0x40U;r.blocked++;continue;}
            live.t4=0;
            if(mode==0 || mode==3){
                /* Active-status scan loads V1 on all four iterations. */
                live.a0=active^other;live.v1=entry->parent.source_player_addresses[3];
                if(pressed&0x20U){
                    int32_t target=H(b,0x302);
                    if(mask&(1U<<((uint32_t)target&31U))){
                        if(target<0 || target>3)goto done;
                        live.a0=(uint32_t)target;live.t4=(uint32_t)amount;
                        live.v1=entry->parent.source_player_addresses[target];
                    }
                }else{
                    int ordinal=pressed&2U?1:pressed&8U?2:3;
                    for(j=0;j<4;j++){
                        if(j==i)continue;
                        live.v1=entry->parent.source_player_addresses[j];
                        if(q->boards[j][0x314])ordinal--;
                        if(!ordinal){
                            if(eligible(q->boards[j])){live.a0=j;live.t4=(uint32_t)amount;}
                            break;
                        }
                    }
                }
            }else if(mode==2){
                uint32_t m=other&mask;int target=m==1?0:m==2?1:m==4?2:m==8?3:-1;
                if(target>=0){
                    live.v1=entry->parent.source_player_addresses[target];
                    if(eligible(q->boards[target])){live.a0=(uint32_t)target;live.t4=(uint32_t)amount;}
                }
            }
            /* BEQZL at 14F08: zero selection stores unchanged
             * pending amount; nonzero selection sends exactly one. */
            if(live.t4)live.t4=1;
            W(b,0x300,(uint32_t)amount-live.t4);
            if(H(b,0x300)!=amount){
                for(j=0;j<4;j++)if(live.v1==entry->parent.source_player_addresses[j])break;
                if(j==4)goto done;
                event|=0x800U;W(q->boards[j],0x306,i);
                W(q->boards[j],0x304,(uint32_t)H(q->boards[j],0x304)+live.t4);
                W(b,0x302,live.a0);r.transfers++;
            }else{event|=0x40U;r.blocked++;}
        }else if((pressed&0x10U) && (other&mask)){
            int32_t old=H(b,0x302);live.t4=(uint32_t)old;
            for(j=1;j<4;j++){
                unsigned target=((uint32_t)old+j)&3U;live.a0=target;
                if(target==i)continue;
                live.v1=entry->parent.source_player_addresses[target];
                if(eligible(q->boards[target])){live.t4=target;break;}
            }
            W(b,0x302,live.t4);
            if(live.t4!=(uint32_t)old){event|=0x400U;r.cycles++;}
        }
    }
    r.call_sp=sweep->call_sp;
    if(mask==0 || !(mask&(mask-1U))){
        /* Stop at the actual winner-rank helper, before match finish. */
        r.branch=2;r.stop_pc=0x80014098U;r.call_a0=1;r.call_ra=0x800153B0U;
    }else{
        r.branch=1;r.stop_pc=0x80015580U;
        if(H(setup->scene,20)!=H(setup->scene,24)){
            W(setup->scene,64,0);W(setup->scene,62,0);
            memcpy(entry->parent.source_scene_be64,setup->scene,64);
        }
    }
    setup->event=event;*slot=*q;*scratch=live;entry->source_stop_pc=r.stop_pc;*out=r;rc=0;
done:
    free(q);return rc;
}
#undef H
#undef W
