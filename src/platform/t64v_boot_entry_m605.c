#include "t64v_boot_entry_m605.h"
#include "../../romloader/t64v_board_buffers_internal.h"
#include "../../romloader/t64v_join_setup_internal.h"
#include "../recovered/scene_input_aggregate.h"
#include "../recovered/scene_dispatch_jump_table.h"
#include "../recovered/marked_rows.h"
#include <stdlib.h>
#include <string.h>
typedef struct {
    T64VBootExchangeM585 exchange;
    T64VOriginalSceneNodeGraphInit nodes;
    T64VBootWorkerM580 boot;
    T64VColdEntryM605 entry;
} Work;
static int ready(const T64VBootWorkerM580 *w)
{
    int cat=t64v_read_be16(w->scene+40),phase=t64v_read_be16(w->scene+20);
    int port=t64v_read_be16(w->scene+62);
    return cat>=0&&cat<=2&&phase==6+2*cat&&port>=0&&port<4&&
        t64v_read_be16(w->scene+22)==phase-1&&t64v_read_be16(w->scene+24)==phase-1&&
        t64v_read_be16(w->scene+26)==phase&&t64v_read_be16(w->scene+42)==3&&
        t64v_read_be16(w->scene+44)==3&&t64v_read_be16(w->scene+46+2*cat)==0&&
        t64v_read_be16(w->scene+64)==(1<<port)&&!t64v_read_be16(w->scene+4)&&
        !t64v_read_be16(w->scene+28)&&!t64v_read_be16(w->scene+30)&&
        !t64v_read_be16(w->scene+68)&&!t64v_read_be16(w->scene+70)&&!w->scene[329]&&
        !w->output_pending&&!w->auxiliary_busy&&!w->globals.resource&&!w->worker_event&&
        !w->dispatch_token&&w->frame_token==1;
}
/* Original 0x8001EBE4 all-ready result after the setup common tail and
 * graph producer. Unlike M516 this is first-match cold history: count
 * stays zero until M471, and every physical board is still inactive.
 * Ready participants have status 7. Connected spectators have
 * status 1 in regular Tetris and 11 when both Bio seats are occupied.
 * These checks use the completed join poll, not the fresh input below. */
static int join_ready(const T64VBootWorkerM580 *w)
{
    const uint8_t *s=w->scene;
    unsigned mask=(uint16_t)t64v_read_be16(s+64),count=0;
    const int phase=t64v_read_be16(s+20);
    const int bio=phase==10;
    int port=t64v_read_be16(s+62);
    if(mask>15U||!t64v_join_setup_selected(s))return 0;
    const unsigned level=t64v_join_level_offset(s);
    for(unsigned i=0;i<4U;i++){
        const uint8_t *p=s+72U+64U*i;
        unsigned connected=t64v_read_be16(w->pads+16U*i)!=0;
        if(mask&(1U<<i)){
            if(!connected||p[63]!=7U||p[62]>1U||p[level]>30U||p[level+1U]>5U)return 0;
            ++count;
        }else if(p[63]!=(bio?11U:1U)*connected)return 0;
    }
    return count>=2U&&(!bio||count==2U)&&port>=0&&port<4&&!t64v_read_be16(s+4)&&
        t64v_read_be16(s+6)==1&&t64v_read_be16(s+18)==phase&&
        t64v_read_be16(s+22)==phase-1&&t64v_read_be16(s+24)==phase-1&&
        t64v_read_be16(s+26)==phase&&
        !t64v_read_be16(s+28)&&!t64v_read_be16(s+30)&&!t64v_read_be16(s+32)&&
        t64v_read_be16(s+42)==1&&t64v_read_be16(s+44)==1&&
        !t64v_read_be16(s+68)&&!t64v_read_be16(s+70)&&!s[329]&&
        !w->output_pending&&!w->auxiliary_busy&&!w->globals.resource&&!w->worker_event&&
        !w->dispatch_token&&w->frame_token==1;
}
static int words(T64VRom *rom,uint32_t offset,uint32_t *out,unsigned n)
{
    uint8_t b[72];
    if(n>18)return -1;
    int rc=t64v_rom_read(rom,offset,b,4*n);
    if(rc)return rc;
    for(unsigned i=0;i<n;i++)out[i]=t64v_read_be32(b+4*i);
    return 0;
}
static int cold_entry(T64VRom *rom,const T64VBootExchangeM585 *e,
    const T64VOriginalSceneNodeGraphInit *g,const T64VBootWorkerM580 *w,
    const T64VSessionInputClockM549 *clock,const T64VRawPad raw[4],uint32_t sp,
    const T64VBootModePaletteM601 *pal,T64VColdEntryM605 *out,int join)
{
    if(!rom||!rom->file||!rom->fully_verified)return -1;
    const T64VBoardBuffer r[]={{rom,sizeof(*rom)},{rom->cache,rom->cache_size},
        {e,sizeof(*e)},{g,sizeof(*g)},{w,sizeof(*w)},{clock,sizeof(*clock)},
        {raw,4*sizeof(*raw)},{pal,sizeof(*pal)},{out,sizeof(*out)}};
    if(!t64v_board_buffers_disjoint(r,9)||!(join?join_ready(w):ready(w))||clock->initialized>1||
       (sp&7U)||sp<0x80270800U+192U||sp>0x80400000U-112U)return -1;
    Work *n=calloc(1,sizeof(*n));if(!n)return T64V_ROM_ERR_MEMORY;
    n->exchange=*e;n->nodes=*g;n->boot=*w;
    T64VColdEntryM605 *a=&n->entry;
    a->clock=*clock;uint8_t pads[64];int rc=-1;
    if(t64v_session_input_m549(&a->clock,w->pads,raw,pads))goto done;
    memcpy(n->boot.pads,pads,64);
    if(t64v_boot_consume_m585(&n->exchange,&n->nodes,&n->boot))goto done;
    int phase=t64v_read_be16(n->boot.scene+20),before=t64v_read_be16(w->scene+20);
    if(phase!=before-1||t64v_read_be16(n->boot.scene+18)!=before||
       t64v_read_be16(n->boot.scene+22)!=phase||t64v_read_be16(n->boot.scene+24)!=phase||
       t64v_read_be16(n->boot.scene+26)!=before||
       t64v_read_be16(n->boot.scene+64)!=t64v_read_be16(w->scene+64))goto done;
    uint8_t expected[360];memcpy(expected,w->scene,sizeof(expected));
    t64v_write_be16(expected+18,(uint16_t)before);
    t64v_write_be16(expected+20,(uint16_t)phase);
    t64v_write_be16(expected+68,t64v_read_be16(expected+70));
    for(unsigned i=0;i<4;i++){
        expected[94+64*i]=0;expected[96+64*i]=0;expected[97+64*i]=0;
    }
    if(memcmp(expected,n->boot.scene,sizeof(expected)))goto done;
    if(t64v_boot_graph_snapshot_m605(&n->exchange,&n->nodes,&n->boot,&a->graph))goto done;
    T64VOriginalSetupStateM468 *s=&a->setup;
    memcpy(s->scene,n->boot.scene,360);memcpy(s->input,pads,64);
    memcpy(s->prepare_masks,pal->prepare_masks,8);memcpy(s->prepare_output,pal->prepare_output,256);
    s->prepare_control=pal->prepare_control;s->event=n->boot.scene_event;
    T64VOriginalSceneInputAggregate agg;
    T64VOriginalSceneJumpTable dispatch={0};
    dispatch.current_scene=(uint16_t)phase;
    if(t64v_original_scene_input_aggregate(pads,&agg)||
       words(rom,0x4bd74U,dispatch.source_targets,18)||
       t64v_original_scene_dispatch_jump_table(&dispatch)||dispatch.selected_pc!=0x800200e8U)goto done;
    a->worker.event_history=n->exchange.previous_event;
    a->worker.flags_or=agg.flags_or;a->worker.counters_sum=agg.counters_sum;
    a->worker.dispatch_token=dispatch.dispatch_token;
    T64VOriginalUpdateHandlerEntry *en=&a->entry;
    en->source_handler_old_s0=0x800dea20U;
    en->source_handler_entry_sp=sp-56U;en->source_handler_caller_ra=0x80020570U;
    en->source_stop_pc=dispatch.selected_pc;
    if(words(rom,0x4bbf4U,en->parent.source_table_targets12,12))goto done;
    for(unsigned i=0;i<4;i++){
        const T64VOriginalSceneLinkedNode *node=&a->graph.linked.nodes[i];
        /* Guard the live stack from accidental alias of a graph allocation. */
        if(node->address<sp+112U&&sp-192U<node->address+4600U)goto done;
        en->parent.source_player_addresses[i]=node->argument0;
        for(unsigned j=0;j<573;j++)t64v_write_be32(a->slot.boards[i]+4*j,a->graph.node_output[i][j]);
        if(t64v_read_be16(a->slot.boards[i]+0x312)!=(int)i||a->slot.boards[i][0x314])goto done;
    }
    a->slot.stop_pc=0x80012ae4U;
    T64VOriginalSetupWorkerReportM469 latch={.active_before=(int16_t)before,
        .queued_before=(int16_t)phase,.requested_before=(int16_t)phase,
        .previous_active_after=(int16_t)before,.active_after=(int16_t)phase,
        .submode_previous_before=t64v_read_be16(w->scene+68),
        .submode_requested_before=t64v_read_be16(w->scene+70),
        .submode_previous_after=t64v_read_be16(s->scene+68),
        .submode_requested_after=t64v_read_be16(s->scene+70),.original_worker_latched=1};
    T64VBoardStartReadyM484 report={0};
    if(t64v_original_board_start_ready_m484(s,&latch,en,&a->slot,&report))goto done;
    a->worker.dispatch_token=report.dispatch_token;a->worker.stop_pc=report.stop_pc;
    for(unsigned i=0;i<4;i++)a->graph.node_output[i][0x320/4]=t64v_read_be32(a->slot.boards[i]+0x320);
    for(unsigned i=0;i<90;i++)a->graph.scene_output[i]=t64v_read_be32(s->scene+4*i);
    a->prefix.global_seed=w->globals.seed;
    if(words(rom,0x800458d8U-0x7ffff400U,a->prefix.layout_table,4)||
       t64v_original_board_create_prefix_m471(s,en,&a->prefix))goto done;
    *out=*a;rc=0;
done:free(n);return rc;
}

int t64v_boot_entry_m605(T64VRom *rom,const T64VBootExchangeM585 *e,
    const T64VOriginalSceneNodeGraphInit *g,const T64VBootWorkerM580 *w,
    const T64VSessionInputClockM549 *clock,const T64VRawPad raw[4],uint32_t sp,
    const T64VBootModePaletteM601 *pal,T64VColdEntryM605 *out)
{
    return cold_entry(rom,e,g,w,clock,raw,sp,pal,out,0);
}
int t64v_boot_join_entry_m732(T64VRom *rom,const T64VBootExchangeM585 *e,
    const T64VOriginalSceneNodeGraphInit *g,const T64VBootWorkerM580 *w,
    const T64VSessionInputClockM549 *clock,const T64VRawPad raw[4],uint32_t sp,
    const T64VBootModePaletteM601 *pal,T64VColdEntryM605 *out)
{
    return cold_entry(rom,e,g,w,clock,raw,sp,pal,out,1);
}
