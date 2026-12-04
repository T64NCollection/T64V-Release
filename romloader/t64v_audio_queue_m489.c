#include "t64v_audio_queue_m489.h"
#include "t64v_board_buffers_internal.h"
#include <string.h>
static T64VAudioQueueNodeM489 *node(T64VAudioQueueM489 *q,uint32_t address)
{
    for(unsigned i=0;i<q->node_count;i++)if(q->nodes[i].address==address)return &q->nodes[i];
    return NULL;
}
static int walk(T64VAudioQueueM489 *q,uint32_t head,uint32_t prev,uint32_t *seen,int pending)
{
    while(head){
        T64VAudioQueueNodeM489 *n=node(q,head);
        if(!n || n->previous!=prev || (pending && n->delay>0x7fffffffU))return -1;
        uint32_t bit=1U<<(unsigned)(n-q->nodes);
        if(*seen&bit)return -1;
        *seen|=bit;prev=head;head=n->next;
    }
    return 0;
}
static int irq(T64VRom *rom,T64VAudioQueueM489 *q,uint32_t arg,uint32_t *saved,uint32_t *command)
{
    uint8_t b[2];unsigned i;
    uint32_t m=q->mi_mask;
    *saved=(q->cp0_status&0xff01U)|(~q->global_mask&0xff00U);
    if(m)m|=(~(q->global_mask>>16))&63U;
    *saved|=m<<16;
    if(t64v_rom_read(rom,0x4C620U+((arg&q->global_mask&0x3f0000U)>>15),b,2))return -1;
    *command=(uint16_t)t64v_read_be16(b);
    for(i=0;i<6;i++){
        if(*command&(1U<<(2*i)))q->mi_mask&=~(1U<<i);
        if(*command&(2U<<(2*i)))q->mi_mask|=1U<<i;
    }
    q->cp0_status=(q->cp0_status&0xffff00ffU)|(arg&q->global_mask&0xff00U);
    return 0;
}
static int enqueue(T64VRom *rom,T64VAudioQueueM489 *queue,
    T64VAudioQueueReportM489 *out,uint32_t parent_sp,uint32_t queue_sp)
{
    T64VAudioQueueM489 q;T64VAudioQueueReportM489 r={0};
    T64VAudioQueueNodeM489 *n,*v,*p=NULL;
    uint32_t seen=0,head,remaining=0;
    if(queue->owner<0x80000048U || queue->owner>0x80800000U-12U ||
       (queue->owner&3U) || queue->mi_mask>63U || queue->node_count>T64V_M489_NODES)return -1;
    q=*queue;
    for(unsigned i=0;i<q.node_count;i++){
        uint32_t a=q.nodes[i].address;
        if(a<0x80000000U || a>0x80800000U-28U || (a&3U) ||
           (a<q.owner+12U && a+28U>q.owner-72U) ||
           (a<parent_sp+40U && a+28U>queue_sp-48U))return -1;
        for(unsigned j=0;j<i;j++)if(a<q.nodes[j].address+28U && q.nodes[j].address<a+28U)return -1;
    }
    if(walk(&q,q.free_head,q.owner,&seen,0) || walk(&q,q.pending_head,q.owner+8U,&seen,1))return -1;
    if(irq(rom,&q,1,&r.irq_saved,&r.mi_commands[0]))return -1;
    if(q.free_head){
        n=node(&q,q.free_head);q.free_head=n->next;
        if(q.free_head)node(&q,q.free_head)->previous=q.owner;
        memcpy(n->message,q.message,16);
        head=q.pending_head;
        while(head){
            v=node(&q,head);
            if(remaining<v->delay){v->delay-=remaining;break;}
            remaining-=v->delay;p=v;head=v->next;
        }
        n->delay=remaining;n->next=head;n->previous=p?p->address:q.owner+8U;
        if(p)p->next=n->address;else q.pending_head=n->address;
        if(head)node(&q,head)->previous=n->address;
        r.inserted=n->address;
    }
    if(irq(rom,&q,r.irq_saved,&r.irq_return,&r.mi_commands[1]))return -1;
    r.return_sp=parent_sp;*queue=q;*out=r;return 0;
}
int t64v_rom_audio_queue_m489(T64VRom *rom,T64VOriginalSetupStateM468 *setup,
    T64VOriginalUpdateHandlerEntry *entry,const T64VBoardConfirmM487 *confirm,
    T64VAudioQueueM489 *queue,T64VAudioQueueReportM489 *out)
{
    T64VAudioQueueM489 q;T64VAudioQueueReportM489 r={0};
    if(!rom || !setup || !entry || !confirm || !queue || !out)return -1;
    const T64VBoardBuffer regions[]={{rom,sizeof(*rom)},{setup,sizeof(*setup)},{entry,sizeof(*entry)},
        {confirm,sizeof(*confirm)},{queue,sizeof(*queue)},{out,sizeof(*out)},{rom->cache,rom->cache_size}};
    if(!t64v_board_buffers_disjoint(regions,sizeof(regions)/sizeof(regions[0])))return -1;
    if(!rom->file || !rom->fully_verified)return T64V_ROM_ERR_REVISION;
    if(entry->source_stop_pc!=0x8003278CU || confirm->stop_pc!=entry->source_stop_pc ||
       entry->parent.source_selected_pc!=0x80015150U || !(entry->parent.source_after_jal_register_a0&0x9000U) ||
       t64v_read_be16(setup->scene+30)!=3 || t64v_read_be16(setup->scene+70)!=0 ||
       memcmp(setup->scene,entry->parent.source_scene_be64,64) ||
       entry->source_parent_sp_after_alloc<112U || confirm->queue_sp!=entry->source_parent_sp_after_alloc-64U ||
       confirm->queue_a1!=confirm->queue_sp+24U || confirm->queue_a2 || confirm->queue_ra!=0x8002B2FCU ||
       queue->owner!=confirm->queue_a0 || queue->owner<0x80000048U || queue->owner>0x80800000U-12U ||
       (queue->owner&3U) || queue->mi_mask>63U || queue->node_count>T64V_M489_NODES ||
       confirm->message_type!=10 || t64v_read_be16(queue->message)!=10 ||
       t64v_read_be16(queue->message+4)!=confirm->message_value)return -1;
    q=*queue;
    if(enqueue(rom,&q,&r,entry->source_parent_sp_after_alloc,confirm->queue_sp))return -1;
    r.return_sp=entry->source_parent_sp_after_alloc;
    if(confirm->mode_code<0){
        if(t64v_read_be16(setup->scene+20)!=t64v_read_be16(setup->scene+24) &&
           t64v_read_be16(setup->scene+4)>=2){
            t64v_write_be16(setup->scene+62,0);t64v_write_be16(setup->scene+64,0);
        }
        r.stop_pc=0x80015580U;
    }else r.stop_pc=0x800258D0U;
    memcpy(entry->parent.source_scene_be64,setup->scene,64);
    entry->source_stop_pc=r.stop_pc;*queue=q;*out=r;return 0;
}

/* Gain-only call from 13D90/13E0C; same queue leaf, different stack. */
int t64v_rom_pause_queue_m528(T64VRom *rom,T64VAudioQueueM489 *queue,
    uint32_t parent_sp,uint32_t queue_sp,T64VAudioQueueReportM489 *out)
{
    if(!rom || !queue || !out || !rom->file || !rom->fully_verified ||
       parent_sp<152U || parent_sp>UINT32_MAX-40U || (parent_sp&7U) ||
       (queue_sp!=parent_sp-88U && queue_sp!=parent_sp-104U) ||
       t64v_read_be16(queue->message)!=10)return -1;
    const T64VBoardBuffer r[]={{rom,sizeof(*rom)},{rom->cache,rom->cache_size},
        {queue,sizeof(*queue)},{out,sizeof(*out)}};
    if(!t64v_board_buffers_disjoint(r,sizeof(r)/sizeof(r[0])))return -1;
    return enqueue(rom,queue,out,parent_sp,queue_sp);
}
