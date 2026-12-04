#include "t64v_cold_session_m613.h"
#include "../../romloader/t64v_board_buffers_internal.h"
#include "../recovered/marked_rows.h"
#include "../recovered/scene_input_aggregate.h"
#include "../../romloader/t64v_board_active_normal_internal.h"
#include <stdlib.h>
#include <string.h>
typedef struct {uint32_t a,n;} Range;
static int spans(const T64VColdPlanM613 *p)
{
    if(p->audio_count<1||p->audio_count>T64V_M489_NODES||
       (p->worker_sp&7U)||p->worker_sp<0x80270800U+1024U)return -1;
    Range r[]={{p->copy_base,T64V_ORIGINAL_RESOURCE_DST_BYTES},
        {p->command_base,T64V_ORIGINAL_RESOURCE_CMD_BYTES},
        {p->boot.node_address[0],4600},{p->boot.node_address[1],4600},
        {p->boot.node_address[2],4600},{p->boot.node_address[3],4600},
        {p->boot.workspace_address[0],T64V_ORIGINAL_WORKSPACE_ALLOC_BYTES},
        {p->boot.workspace_address[1],T64V_ORIGINAL_WORKSPACE_ALLOC_BYTES},
        {p->worker_sp-1024U,1136U},{p->scratch_guest,T64V_BOOT_IMAGE_BYTES_M592},
        {p->resource_payload,128U},{p->audio_object,84U},{p->audio_nodes,32U*p->audio_count}};
    for(unsigned i=0;i<sizeof(r)/sizeof(r[0]);i++){
        if((r[i].a&3U)||r[i].a<0x80270800U||r[i].a>0x80400000U-r[i].n)return -1;
        for(unsigned j=0;j<i;j++)
            if(r[i].a<r[j].a+r[j].n&&r[j].a<r[i].a+r[i].n)return -1;
    }
    return 0;
}
int t64v_cold_init_m613(T64VRom *rom,const T64VColdPlanM613 *p,const char *dir,
    T64VOriginalInitHook hook,void *ctx,T64VColdSessionM613 *out)
{
    if(!rom||!p||!hook)return -1;
    const T64VBoardBuffer r[]={{rom,sizeof(*rom)},{rom->cache,rom->cache_size},
        {p,sizeof(*p)},{out,sizeof(*out)},{dir,dir?strlen(dir)+1:0},
        {p->boot.workspace_initial[0],T64V_ORIGINAL_WORKSPACE_ALLOC_BYTES},
        {p->boot.workspace_initial[1],T64V_ORIGINAL_WORKSPACE_ALLOC_BYTES}};
    const T64VBootWorkerM580 *w=&p->boot.initial_worker;
    if(!t64v_board_buffers_disjoint(r,7)||spans(p)||p->boot.resources||
       w->output_pending||w->auxiliary_busy||w->worker_event||w->scene_event||
       w->globals.resource||w->dispatch_token||w->frame_token)return -1;
    T64VColdSessionM613 *n=calloc(1,sizeof(*n));if(!n)return T64V_ROM_ERR_MEMORY;
    int rc=dir?t64v_session_save_load_m550(dir,&n->save):1;
    if(rc<0)rc=T64V_COLD_SCORE_LOAD_FAILED;
    else if(rc==1)rc=t64v_session_save_defaults_m550(rom,&n->save);
    if(!rc)rc=t64v_rom_boot_owner_m584(rom,&p->boot,p->copy_base,p->command_base,
        p->resource_payload,hook,ctx,&n->boot);
    if(!rc)rc=t64v_boot_exchange_init_m585(&n->exchange,&n->boot.head,0);
    if(!rc)rc=t64v_rom_read(rom,0x800481e4U-0x7ffff400U,n->palette.prepare_masks,8);
    if(!rc){
        n->palette.prepare_control=p->prepare_control;
        for(unsigned i=0;i<2;i++){
            n->service.render.slot_address[i]=n->boot.workspace_global[i];
            memcpy(n->service.render.slot[i],n->boot.workspace[i]+8,T64V_BOOT_IMAGE_BYTES_M592);
        }
        n->service.display_guest=n->service.render.slot_address[1];
        n->audio.loader.disabled=1;n->audio.resource.object_address=p->audio_object;
        T64VAudioQueueM489 *q=&n->audio.queue;
        q->owner=p->audio_object+72;q->node_count=p->audio_count;q->free_head=p->audio_nodes;
        for(unsigned i=0;i<q->node_count;i++){
            q->nodes[i].address=p->audio_nodes+32*i;
            q->nodes[i].previous=i?q->nodes[i-1].address:q->owner;
            q->nodes[i].next=i+1<q->node_count?p->audio_nodes+32*(i+1):0;
        }
        n->state=T64V_COLD_MENU_M613;n->worker_sp=p->worker_sp;n->scratch_guest=p->scratch_guest;
        n->arena_cursor=T64V_BOARD_DISPLAY_BASE;n->layout=p->layout;*out=*n;
    }
    free(n);return rc;
}
/* A live frame stops after consuming the encoded graph and latching input.
 * Keep this ordering across the title loop. The ordinary boot menu begins
 * before that poll and cannot consume the same frame a second time. */
static int enter_title(T64VColdSessionM613 *n)
{
    T64VMultiFrameM505 *f=&n->frame;
    T64VBootWorkerM580 *w=&n->boot.worker;
    T64VOriginalSceneInputAggregate a;
    if(f->entry.source_stop_pc!=0x8001fa70U||f->worker.dispatch_token||
       !t64v_board_outer_history(f->setup.scene,f->entry.parent.source_selected_pc)||
       !t64v_board_main_mode_scene_m564(f->setup.scene)||
       memcmp(f->entry.parent.source_scene_be64,f->setup.scene,64)||
       t64v_original_scene_input_aggregate(f->setup.input,&a)||
       a.flags_or!=f->worker.flags_or||a.counters_sum!=f->worker.counters_sum||
       f->worker.event_history!=f->graph.state.previous_event_word||
       f->audio.disabled!=1||n->audio.resource.phase)return -1;
    int rc=t64v_boot_import_graph_m712(&n->exchange,&n->boot.graph,&f->graph);
    if(rc)return rc;
    memcpy(w->scene,f->setup.scene,sizeof w->scene);
    memcpy(w->pads,f->setup.input,sizeof w->pads);
    w->globals.seed=f->finish.global_seed;w->globals.resource=f->finish.global_800dd554;
    w->scene_event=f->setup.event;w->dispatch_token=f->worker.dispatch_token;
    w->output_pending=!!n->service.queued_resource;w->auxiliary_busy=n->service.render.transition.gate.busy;
    memcpy(n->palette.prepare_masks,f->setup.prepare_masks,sizeof n->palette.prepare_masks);
    memcpy(n->palette.prepare_output,f->setup.prepare_output,sizeof n->palette.prepare_output);
    n->palette.prepare_control=f->setup.prepare_control;
    n->state=T64V_COLD_RETURNED_TITLE_M712;
    return 0;
}

static int leave_title(T64VColdSessionM613 *n)
{
    T64VMultiFrameM505 *f=&n->frame;
    const T64VBootWorkerM580 *w=&n->boot.worker;
    T64VOriginalSceneInputAggregate a;
    if(!t64v_board_main_mode_scene_m564(w->scene)||t64v_original_scene_input_aggregate(w->pads,&a))return -1;
    int rc=t64v_boot_graph_snapshot_m605(&n->exchange,&n->boot.graph,w,&f->graph);
    if(rc)return rc;
    /* Menu handlers only transform the graph's encoded representation.
     * The four decoded player records remain live throughout the title. */
    for(unsigned i=0;i<4;i++){
        if(f->entry.parent.source_player_addresses[i]!=f->graph.linked.nodes[i].argument0)return -1;
        for(unsigned j=0;j<573;j++)
            t64v_write_be32(f->slot.boards[i]+4*j,f->graph.node_output[i][j]);
    }
    memcpy(f->setup.scene,w->scene,sizeof w->scene);
    memcpy(f->setup.input,w->pads,sizeof w->pads);
    memcpy(f->entry.parent.source_scene_be64,w->scene,64);
    memcpy(f->entry.parent.controller.controller_input64,w->pads,64);
    memcpy(f->setup.prepare_output,n->palette.prepare_output,sizeof n->palette.prepare_output);
    f->setup.event=w->scene_event;f->finish.global_seed=w->globals.seed;
    f->finish.global_800dd554=w->globals.resource;
    f->worker.event_history=n->exchange.previous_event;f->worker.flags_or=a.flags_or;
    f->worker.counters_sum=a.counters_sum;f->worker.dispatch_token=w->dispatch_token;
    n->state=T64V_COLD_LIVE_M613;return 0;
}

static int tick(T64VRom *rom,T64VColdSessionM613 *n,const T64VRawPad raw[4],
    const T64VBootDeliveryM596 *d,T64VColdReportM613 *out,T64VLiveWorkspaceM673 *workspace,T64VMenuWorkspaceM675 *menu)
{
    if(!rom)return -1;
    const T64VBoardBuffer r[]={{rom,sizeof(*rom)},{rom->cache,rom->cache_size},
        {n,sizeof(*n)},{raw,4*sizeof(*raw)},{d,sizeof(*d)},{out,sizeof(*out)}};
    if(!t64v_board_buffers_disjoint(r,6)||d->complete>1||
       (!d->complete&&(d->payload||d->scratch))||
       (d->complete&&(d->scratch!=n->scratch_guest||n->service.render.selector>1||
        d->payload!=n->service.render.slot_address[n->service.render.selector])))return -1;
    T64VColdReportM613 report={.before=n->state,.after=n->state};
    T64VBootWorkerM580 *w=&n->boot.worker;
    if(n->state==T64V_COLD_MENU_M613){
        int phase=t64v_read_be16(w->scene+20);
        int ready=(phase==6||phase==8||phase==10)&&t64v_read_be16(w->scene+22)==phase-1;
        if(!ready){
            int rc=menu?t64v_boot_setup_workspace_m675(rom,&n->exchange,&n->boot.graph,w,&n->clock,raw,
                n->worker_sp,&n->service,d,&n->palette,NULL,NULL,&report.menu,menu):
                t64v_boot_setup_tick_m603(rom,&n->exchange,&n->boot.graph,w,&n->clock,raw,
                n->worker_sp,&n->service,d,&n->palette,NULL,NULL,&report.menu);
            if(!rc)*out=report;
            return rc;
        }
        if(d->complete)return -1;
        T64VColdEntryM605 *e=malloc(sizeof(*e));
        T64VColdSessionM613 *s=malloc(sizeof(*s));
        if(!e||!s){free(e);free(s);return T64V_ROM_ERR_MEMORY;}
        *s=*n;T64VBoardDisplayArenaM475 a={s->arena,sizeof(s->arena),s->arena_cursor};
        uint8_t saved[12+sizeof(s->save.working)]={0};
        memcpy(saved+12,s->save.working,sizeof(s->save.working));
        int rc=t64v_boot_entry_m605(rom,&n->exchange,&n->boot.graph,w,&n->clock,raw,n->worker_sp,&n->palette,e);
        if(!rc)rc=t64v_boot_board_m606(rom,e,&s->layout,&a,saved,sizeof(saved),w->globals.resource,&s->frame);
        if(!rc)rc=t64v_boot_publish_m607(rom,&s->frame,&s->producer);
        if(!rc)rc=t64v_boot_game_submit_m609(&s->frame,&s->service);
        if(!rc){s->clock=e->clock;s->arena_cursor=a.cursor;s->state=T64V_COLD_PUBLISHED_M613;
            *n=*s;report.after=n->state;*out=report;}
        free(s);free(e);return rc;
    }
    if(n->state==T64V_COLD_PUBLISHED_M613){
        if(!d->complete)return 1;
        T64VColdSessionM613 *s=malloc(sizeof(*s));if(!s)return T64V_ROM_ERR_MEMORY;
        *s=*n;int rc=t64v_boot_game_deliver_m609(rom,&s->frame,&s->service,d);
        if(!rc)rc=t64v_boot_game_next_m609(rom,&s->frame,&s->producer,&s->service,&s->clock,raw);
        if(!rc){s->state=T64V_COLD_LIVE_M613;*n=*s;report.after=n->state;*out=report;}
        free(s);return rc;
    }
    /* The mode handler resets its timer on any latched input. A neutral
     * expired tick enters attract directly; Cross returns to the title. */
    uint32_t flags=n->frame.worker.flags_or;
    int entering=n->state==T64V_COLD_LIVE_M613&&n->frame.worker.stop_pc==0x8001fa70U&&
        !n->service.queued_resource&&!n->service.render.transition.gate.busy&&
        ((flags&0x4000U)||(!flags&&t64v_read_be16(n->frame.setup.scene+8)<0));
    if(entering||n->state==T64V_COLD_RETURNED_TITLE_M712){
        int leaving=!entering&&t64v_read_be16(w->scene+18)==4&&t64v_read_be16(w->scene+20)==4&&
            !w->output_pending&&!w->auxiliary_busy;
        /* Stage transfers and their following tick as one owner transaction.
         * Ordinary title simulation uses the smaller menu workspace. */
        T64VColdSessionM613 *s=n;
        if(entering||leaving){
            s=malloc(sizeof(*s));if(!s)return T64V_ROM_ERR_MEMORY;
            *s=*n;
        }
        int rc=entering?enter_title(s):0;
        if(!rc&&leaving)rc=leave_title(s);
        if(!rc&&leaving)rc=tick(rom,s,raw,d,&report,workspace,menu);
        else if(!rc)rc=t64v_boot_title_resume_m712(rom,&s->exchange,&s->boot.graph,&s->boot.worker,
            &s->clock,raw,s->worker_sp,&s->service,d,&s->palette,&report.menu,menu);
        if(!rc){report.before=n->state;report.after=s->state;if(s!=n)*n=*s;*out=report;}
        if(s!=n)free(s);
        return rc;
    }
    if(n->state!=T64V_COLD_LIVE_M613)return -1;
    T64VBoardDisplayArenaM475 a={n->arena,sizeof(n->arena),n->arena_cursor};
    T64VSingleSessionM546 session={&n->frame,&n->layout,&a,&n->audio,&n->save};
    int rc;
    if(n->frame.worker.stop_pc==0x8001fa70U&&t64v_read_be16(n->frame.setup.scene+4)>=2)
        rc=t64v_boot_join_dispatch_m748(rom,&session,&n->service,d,&n->clock,raw,NULL,&report.live,workspace,1);
    else rc=workspace?t64v_boot_live_workspace_m673(rom,&session,&n->service,d,&n->clock,raw,&report.live,workspace):
        t64v_boot_live_tick_m611(rom,&session,&n->service,d,&n->clock,raw,&report.live);
    if(!rc){n->arena_cursor=a.cursor;*out=report;}
    return rc;
}

int t64v_cold_tick_m613(T64VRom *rom,T64VColdSessionM613 *n,const T64VRawPad raw[4],
    const T64VBootDeliveryM596 *d,T64VColdReportM613 *out)
{
    return tick(rom,n,raw,d,out,NULL,NULL);
}
int t64v_cold_tick_workspace_m673(T64VRom *rom,T64VColdSessionM613 *n,const T64VRawPad raw[4],
    const T64VBootDeliveryM596 *d,T64VColdReportM613 *out,T64VLiveWorkspaceM673 *workspace)
{
    if(!workspace)return -1;
    return tick(rom,n,raw,d,out,workspace,NULL);
}

int t64v_cold_tick_workspaces_m675(T64VRom *rom,T64VColdSessionM613 *n,const T64VRawPad raw[4],
    const T64VBootDeliveryM596 *d,T64VColdReportM613 *out,T64VLiveWorkspaceM673 *live,T64VMenuWorkspaceM675 *menu)
{
    if(!live||!menu)return -1;
    return tick(rom,n,raw,d,out,live,menu);
}
