#include "t64v_boot_mode_m601_internal.h"
#include "../../romloader/t64v_join_setup_internal.h"
#include "t64v_boot_setup_m603.h"
#include "../recovered/scene_input_aggregate.h"
#include "../recovered/scene_input_clear.h"
#include "../../romloader/t64v_boot_dispatch_m586_internal.h"
#include "../../romloader/t64v_boot_tail_m588.h"
#include "../../romloader/t64v_boot_render_m599.h"
#include "../../romloader/t64v_outer_setup_m513.h"
#include "../../romloader/t64v_board_buffers_internal.h"
#include "../../src/recovered/marked_rows.h"
#include <stdlib.h>
#include <string.h>
struct T64VMenuWorkspaceM675 {
    T64VRom *rom;
    T64VBootExchangeM585 exchange;
    T64VOriginalSceneNodeGraphInit graph;
    T64VBootServiceM596 service;
    const T64VBootServiceM596 *original;
    uint32_t queued,dirty;
    T64VMenuWorkspaceReportM675 stats;
    T64VMenuErrorM688 error;
    T64VBootModePaletteM601 palette;
    T64VSessionInputClockM549 clock;
    T64VRawPad raw[4];
    T64VBootDeliveryM596 delivery;
    T64VBootWorkerHookM580 event;
    void *ctx;
    unsigned polled,join_start;
    T64VColdSetupBodyM603 cold_body;
};
typedef T64VMenuWorkspaceM675 Stage;
static int mark(Stage *s,unsigned stage,int rc)
{
    if(rc&&!s->error.stage)s->error=(T64VMenuErrorM688){stage,rc};
    return rc;
}
T64VMenuErrorM688 t64v_menu_workspace_error_m688(const T64VMenuWorkspaceM675 *s)
{
    return s?s->error:(T64VMenuErrorM688){0};
}
static const T64VBootServiceM596 *view(const Stage *s)
{
    return s->dirty?&s->service:s->original;
}
static T64VBootServiceM596 *writable(Stage *s)
{
    if(!s->dirty){s->service=*s->original;s->dirty=1;}
    s->service.queued_resource=s->queued;
    return &s->service;
}
T64VMenuWorkspaceM675 *t64v_menu_workspace_create_m675(void)
{
    Stage *s=malloc(sizeof(*s));if(s){s->stats=(T64VMenuWorkspaceReportM675){0};s->error=(T64VMenuErrorM688){0};}return s;
}
void t64v_menu_workspace_destroy_m675(T64VMenuWorkspaceM675 *s){free(s);}
int t64v_menu_workspace_report_m675(const T64VMenuWorkspaceM675 *s,T64VMenuWorkspaceReportM675 *out)
{
    const T64VBoardBuffer r[]={{s,sizeof(*s)},{out,sizeof(*out)}};
    if(!t64v_board_buffers_disjoint(r,2))return -1;
    *out=s->stats;return 0;
}
static int resource(Stage *s,T64VBootWorkerM580 *w)
{
    if(!s->delivery.complete)return 0;
    if(!s->queued||s->queued!=w->globals.resource)return -1;
    uint32_t handle=w->globals.resource;
    int large;
    int status=t64v_rom_boot_image_handle_m701(s->rom,handle,&large);
    if(status)return status;
    T64VBootServiceM596 *mut=writable(s);
    int rc=large?t64v_boot_render_acquire_m593(s->rom,w,&mut->render,s->delivery.payload,s->delivery.scratch):
        t64v_boot_render_acquire_m599(s->rom,w,&mut->render,s->delivery.payload,s->delivery.scratch);
    if(!rc)s->queued=0;
    return rc;
}
static int external(void *ctx,enum T64VOriginalWorkerCallback kind,
    T64VBootWorkerM580 *w,uint32_t a,uint32_t b,uint32_t c)
{
    Stage *s=ctx;
    if(kind==T64V_ORIGINAL_WORKER_POLL){
        if(s->polled++)return mark(s,2,-1);
        int rc=resource(s,w);if(rc)return mark(s,3,rc);
        uint8_t next[64];
        if(t64v_session_input_m549(&s->clock,w->pads,s->raw,next))return mark(s,4,-1);
        memcpy(w->pads,next,64);return 0;
    }
    if(kind==T64V_ORIGINAL_WORKER_EVENT)return mark(s,5,s->event?s->event(s->ctx,kind,w,a,b,c):-1);
    if(kind==T64V_ORIGINAL_WORKER_EMPTY){
        const T64VBootServiceM596 *current=view(s);
        if(current->render.selector>1)return mark(s,6,-1);
        if(w->output_pending||!w->auxiliary_busy||current->render.transition.gate.counter>=64)return 0;
        T64VBootServiceM596 *mut=writable(s);
        int rc=t64v_boot_render_step_m594(w,&mut->render,&mut->display_guest);
        return mark(s,6,rc<0?rc:0);
    }
    if(kind==T64V_ORIGINAL_WORKER_SUBMIT){
        if(s->queued||w->output_pending!=1||!w->globals.resource||w->auxiliary_busy)return mark(s,7,-1);
        s->queued=w->globals.resource;return 0;
    }
    return -1;
}
static int boundary(void *ctx,T64VBootWorkerM580 *w,int after)
{
    Stage *s=ctx;
    if(!after)return mark(s,8,t64v_boot_consume_m585(&s->exchange,&s->graph,w));
    int rc=s->cold_body?t64v_boot_tail_silent_m603(s->rom,w,s->exchange.previous_event):
        t64v_boot_tail_silent_m601(s->rom,w,s->exchange.previous_event);
    return rc?mark(s,9,rc):mark(s,10,t64v_boot_produce_m585(&s->exchange,&s->graph,w));
}
typedef struct {
    T64VOriginalScene1217CompleteContext callbacks;
    T64VRom *rom;
} AttractCallbacks;

static void attract_call(void *opaque,int call,T64VOriginalScene1217 *scene,
    T64VOriginalScene1217Args args)
{
    AttractCallbacks *ctx=opaque;
    if(ctx->callbacks.error)return;
    if(call!=T64V_SCENE1217_TRANSITION){
        static const uint32_t addresses[]={0x80041d40U,0x80041d48U,0x80042290U,
            0x80042298U,0x8004229cU,0x800422a4U,0x800422a8U};
        unsigned index=call==T64V_SCENE1217_STATE17_COMPLETE?0U:(unsigned)call;
        uint8_t word[4];
        int rc=t64v_rom_read(ctx->rom,addresses[index]-0x7ffff400U,word,sizeof word);
        if(rc){ctx->callbacks.error=rc;return;}
        ctx->callbacks.resources->live_source_words[index]=t64v_read_be32(word);
    }
    t64v_original_scene1217_complete_invoke(&ctx->callbacks,call,scene,args);
}

static int attract_tick(Stage *s,T64VBootWorkerM580 *w)
{
    T64VOriginalSceneInputAggregate input;
    if(t64v_original_scene_input_aggregate(w->pads,&input))return -1;
    T64VOriginalScene1217 scene={.output_pending=w->output_pending,
        .auxiliary_busy=w->auxiliary_busy,.scene17_phase=w->globals.title_word,
        .global_event=w->scene_event};
    memcpy(scene.scene_ram,w->scene,sizeof scene.scene_ram);
    memcpy(scene.runtime_input,w->pads,sizeof scene.runtime_input);
    T64VOriginalScene1217Resources res={.output_resource=w->globals.resource};
    AttractCallbacks ctx={.callbacks={.resources=&res,.runtime_input_tail4=w->pads+60},.rom=s->rom};
    if(t64v_original_scene1217(&scene,input.flags_or,attract_call,&ctx)<0)return -1;
    if(ctx.callbacks.error)return ctx.callbacks.error;
    memcpy(w->scene,scene.scene_ram,sizeof scene.scene_ram);
    memcpy(w->pads,scene.runtime_input,sizeof scene.runtime_input);
    w->globals.resource=res.output_resource;
    w->globals.title_word=scene.scene17_phase;
    w->scene_event=scene.global_event;
    return 0;
}
static int cold_join(Stage *s,T64VBootWorkerM580 *w,
    T64VOriginalSetupStateM468 *setup,const T64VOriginalSceneInputAggregate *input,
    T64VOuterSetupM513 *report)
{
    typedef struct {
        T64VOriginalSceneDispatchComposed graph;
        T64VBoardCreateSlotM472 slot;
    } Join;
    Join *join=calloc(1,sizeof(*join));
    if(!join)return T64V_ROM_ERR_MEMORY;
    int rc=t64v_boot_graph_snapshot_m605(&s->exchange,&s->graph,w,&join->graph);
    if(!rc){
        for(unsigned i=0;i<4;i++)for(unsigned j=0;j<573;j++)
            t64v_write_be32(join->slot.boards[i]+4*j,join->graph.node_output[i][j]);
        rc=t64v_rom_cold_join_body_m727(s->rom,setup,input->flags_or,
            input->counters_sum,&join->slot,report);
    }
    /* The ordinary owner still refuses all-ready. Only the isolated M733
     * constructor permits this request on its private staged copy. */
    if(!rc&&report->action==T64V_OUTER_SETUP_JOIN_START&&!s->join_start)rc=T64V_ROM_ERR_BOUND;
    if(!rc){
        for(unsigned i=0;i<4;i++)
            join->graph.node_output[i][0x320/4]=t64v_read_be32(join->slot.boards[i]+0x320);
        rc=t64v_boot_import_graph_m712(&s->exchange,&s->graph,&join->graph);
    }
    free(join);return rc;
}
static int mode(void *ctx,T64VBootWorkerM580 *w)
{
    Stage *s=ctx;
    unsigned phase=t64v_read_be16(w->scene+20);
    if(phase>=12&&phase<=17)return s->cold_body?mark(s,14,attract_tick(s,w)):-1;
    T64VOriginalSetupStateM468 setup={0};
    memcpy(setup.scene,w->scene,360);memcpy(setup.input,w->pads,64);
    memcpy(setup.prepare_masks,s->palette.prepare_masks,8);
    memcpy(setup.prepare_output,s->palette.prepare_output,256);
    setup.prepare_control=s->palette.prepare_control;setup.event=w->scene_event;
    T64VOuterSetupM513 r;
    int rc;
    if(t64v_read_be16(w->scene+20)==4)
        rc=s->cold_body?t64v_rom_cold_main_mode_m693(s->rom,&setup,w->output_pending,w->auxiliary_busy,
            view(s)->render.transition.gate.counter,&r,&w->globals.resource):
            t64v_rom_main_mode_body_m562(s->rom,&setup,w->output_pending,w->auxiliary_busy,
            view(s)->render.transition.gate.counter,&r);
    else{
        if(!s->cold_body||w->output_pending||w->auxiliary_busy)return mark(s,12,-1);
        T64VOriginalSceneInputAggregate input;
        if(t64v_original_scene_input_aggregate(w->pads,&input))return mark(s,12,-1);
        if(t64v_read_be16(setup.scene+44)==1&&t64v_join_setup_selected(setup.scene))
            rc=cold_join(s,w,&setup,&input,&r);
        else rc=s->cold_body(s->rom,&setup,input.flags_or,input.counters_sum,&r);
    }
    if(rc)return mark(s,t64v_read_be16(w->scene+20)==4?11:12,rc);
    memcpy(w->scene,setup.scene,360);memcpy(w->pads,setup.input,64);
    memcpy(s->palette.prepare_output,setup.prepare_output,256);w->scene_event=setup.event;
    return 0;
}
static int tick(T64VRom *rom,T64VBootExchangeM585 *e,
    T64VOriginalSceneNodeGraphInit *g,T64VBootWorkerM580 *w,
    T64VSessionInputClockM549 *clock,const T64VRawPad raw[4],uint32_t sp,
    T64VBootServiceM596 *s,const T64VBootDeliveryM596 *d,T64VBootModePaletteM601 *palette,
    T64VBootWorkerHookM580 event,void *ctx,T64VBootWorkerReportM580 *out,T64VColdSetupBodyM603 body,Stage *workspace,int after_poll,int join_start)
{
    if(!rom)return -1;
    const T64VBoardBuffer r[]={{rom,sizeof(*rom)},{rom->cache,rom->cache_size},
        {e,sizeof(*e)},{g,sizeof(*g)},{w,sizeof(*w)},{clock,sizeof(*clock)},
        {raw,4*sizeof(*raw)},{s,sizeof(*s)},{d,sizeof(*d)},{palette,sizeof(*palette)},{out,sizeof(*out)},{workspace,workspace?sizeof(*workspace):0}};
    if(!t64v_board_buffers_disjoint(r,12))return -1;
    if(workspace)workspace->error=(T64VMenuErrorM688){0};
    if(clock->initialized>1||d->complete>1||(after_poll&&d->complete&&!s->queued_resource)||
       (!d->complete&&(d->payload||d->scratch))||w->output_pending>1||
       !!s->queued_resource!=!!w->output_pending||
       (s->queued_resource&&s->queued_resource!=w->globals.resource)||
       s->render.transition.gate.busy!=w->auxiliary_busy)return workspace?mark(workspace,1,-1):-1;
    Stage *n=workspace?workspace:t64v_menu_workspace_create_m675();if(!n)return T64V_ROM_ERR_MEMORY;
    if(n->stats.ticks==UINT32_MAX){if(!workspace)free(n);return -1;}
    n->original=s;n->queued=s->queued_resource;n->dirty=workspace?0:1;
    if(n->dirty)n->service=*s;
    n->rom=rom;n->exchange=*e;n->graph=*g;n->palette=*palette;
    n->clock=*clock;memcpy(n->raw,raw,sizeof(n->raw));n->delivery=*d;
    n->event=event;n->ctx=ctx;n->polled=0;n->cold_body=body;n->join_start=(unsigned)join_start;
    int rc=(after_poll?t64v_rom_boot_resume_m712:t64v_rom_boot_dispatch_m601)(rom,w,sp,external,n,out,boundary,n,mode,n);
    if(rc)mark(n,13,rc);
    if(!rc){
        *e=n->exchange;*g=n->graph;*palette=n->palette;*clock=n->clock;
        if(n->dirty){n->service.queued_resource=n->queued;*s=n->service;n->stats.image_transactions++;}
        else{s->queued_resource=n->queued;n->stats.image_skips++;}
        n->stats.ticks++;
    }
    if(!workspace)free(n);
    return rc;
}

int t64v_boot_title_resume_m712(T64VRom *rom,T64VBootExchangeM585 *e,
    T64VOriginalSceneNodeGraphInit *g,T64VBootWorkerM580 *w,
    T64VSessionInputClockM549 *clock,const T64VRawPad raw[4],uint32_t sp,
    T64VBootServiceM596 *s,const T64VBootDeliveryM596 *d,T64VBootModePaletteM601 *palette,
    T64VBootWorkerReportM580 *out,Stage *workspace)
{
    return tick(rom,e,g,w,clock,raw,sp,s,d,palette,NULL,NULL,out,t64v_rom_cold_setup_body_m603,workspace,1,0);
}
int t64v_boot_mode_tick_internal_m603(T64VRom *rom,T64VBootExchangeM585 *e,
    T64VOriginalSceneNodeGraphInit *g,T64VBootWorkerM580 *w,
    T64VSessionInputClockM549 *clock,const T64VRawPad raw[4],uint32_t sp,
    T64VBootServiceM596 *s,const T64VBootDeliveryM596 *d,T64VBootModePaletteM601 *palette,
    T64VBootWorkerHookM580 event,void *ctx,T64VBootWorkerReportM580 *out,T64VColdSetupBodyM603 body)
{
    return tick(rom,e,g,w,clock,raw,sp,s,d,palette,event,ctx,out,body,NULL,0,0);
}
int t64v_boot_mode_workspace_internal_m675(T64VRom *rom,T64VBootExchangeM585 *e,
    T64VOriginalSceneNodeGraphInit *g,T64VBootWorkerM580 *w,
    T64VSessionInputClockM549 *clock,const T64VRawPad raw[4],uint32_t sp,
    T64VBootServiceM596 *s,const T64VBootDeliveryM596 *d,T64VBootModePaletteM601 *palette,
    T64VBootWorkerHookM580 event,void *ctx,T64VBootWorkerReportM580 *out,T64VMenuWorkspaceM675 *workspace,T64VColdSetupBodyM603 body)
{
    if(!workspace)return -1;
    return tick(rom,e,g,w,clock,raw,sp,s,d,palette,event,ctx,out,body,workspace,0,0);
}
int t64v_boot_mode_tick_m601(T64VRom *rom,T64VBootExchangeM585 *e,
    T64VOriginalSceneNodeGraphInit *g,T64VBootWorkerM580 *w,
    T64VSessionInputClockM549 *clock,const T64VRawPad raw[4],uint32_t sp,
    T64VBootServiceM596 *s,const T64VBootDeliveryM596 *d,T64VBootModePaletteM601 *palette,
    T64VBootWorkerHookM580 event,void *ctx,T64VBootWorkerReportM580 *out)
{
    return t64v_boot_mode_tick_internal_m603(rom,e,g,w,clock,raw,sp,s,d,palette,event,ctx,out,NULL);
}

int t64v_boot_join_transition_m733(T64VRom *rom,T64VBootExchangeM585 *e,
    T64VOriginalSceneNodeGraphInit *g,T64VBootWorkerM580 *w,
    T64VSessionInputClockM549 *clock,const T64VRawPad raw[4],uint32_t sp,
    T64VBootServiceM596 *s,const T64VBootDeliveryM596 *d,T64VBootModePaletteM601 *palette,
    T64VBootWorkerReportM580 *out)
{
    return tick(rom,e,g,w,clock,raw,sp,s,d,palette,NULL,NULL,out,
        t64v_rom_cold_setup_body_m603,NULL,0,1);
}
