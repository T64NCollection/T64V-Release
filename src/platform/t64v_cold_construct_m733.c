#include "t64v_cold_construct_m733.h"
#include "t64v_boot_mode_m601_internal.h"
#include "../../romloader/t64v_board_buffers_internal.h"
#include "../../romloader/t64v_board_active_normal_internal.h"
#include "../../romloader/t64v_join_setup_internal.h"
#include "../recovered/marked_rows.h"
#include <stdlib.h>
#include <string.h>

static int initial_join(const T64VColdSessionM613 *n)
{
    const T64VBootWorkerM580 *w=&n->boot.worker;
    unsigned mask=(uint16_t)t64v_read_be16(w->scene+64);
    return n->state==T64V_COLD_MENU_M613 &&
        t64v_join_setup_selected(w->scene) &&
        t64v_read_be16(w->scene+42)==1 && t64v_read_be16(w->scene+44)==1 &&
        !t64v_read_be16(w->scene+4) &&
        mask && !(mask&~15U) && (mask&(mask-1U)) &&
        !w->output_pending && !w->auxiliary_busy && !w->globals.resource &&
        !n->service.queued_resource && !n->service.render.transition.gate.busy &&
        n->audio.loader.disabled==1 && !n->audio.resource.phase;
}

/* Shared construction helpers operate on a private owner copy. Each
 * publishes exactly one existing original worker boundary. */
static int publish_join(T64VRom *rom,T64VColdSessionM613 *n,const T64VRawPad raw[4])
{
    if(n->state!=T64V_COLD_MENU_M613||n->service.queued_resource||
       n->service.render.transition.gate.busy||n->audio.loader.disabled!=1||
       n->audio.resource.phase)return -1;
    T64VColdEntryM605 *entry=malloc(sizeof(*entry));
    if(!entry)return T64V_ROM_ERR_MEMORY;
    T64VBootWorkerM580 *w=&n->boot.worker;
    int rc=t64v_boot_join_entry_m732(rom,&n->exchange,&n->boot.graph,w,
        &n->clock,raw,n->worker_sp,&n->palette,entry);
    T64VBoardDisplayArenaM475 arena={n->arena,sizeof(n->arena),n->arena_cursor};
    uint8_t saved[12+sizeof(n->save.working)]={0};
    memcpy(saved+12,n->save.working,sizeof(n->save.working));
    if(!rc)rc=t64v_boot_board_m606(rom,entry,&n->layout,&arena,saved,sizeof(saved),
        w->globals.resource,&n->frame);
    if(!rc)rc=t64v_boot_publish_m607(rom,&n->frame,&n->producer);
    if(!rc)rc=t64v_boot_join_game_submit_m734(&n->frame,&n->service);
    if(!rc){n->clock=entry->clock;n->arena_cursor=arena.cursor;n->state=T64V_COLD_PUBLISHED_M613;}
    free(entry);return rc;
}

static int deliver_join(T64VRom *rom,T64VColdSessionM613 *n,const T64VRawPad raw[4],
    const T64VBootDeliveryM596 *delivery)
{
    if(n->state!=T64V_COLD_PUBLISHED_M613||n->audio.loader.disabled!=1||
       n->audio.resource.phase)return -1;
    int rc=t64v_boot_join_game_deliver_m734(rom,&n->frame,&n->service,delivery);
    if(!rc)rc=t64v_boot_join_game_next_m734(rom,&n->frame,&n->producer,&n->service,&n->clock,raw);
    if(!rc)n->state=T64V_COLD_LIVE_M613;
    return rc;
}

int t64v_cold_construct_m733(T64VRom *rom,const T64VColdSessionM613 *initial,
    const T64VRawPad raw12[12],const T64VBootDeliveryM596 *delivery,T64VColdConstructM733 *out)
{
    if(!rom||!rom->file||!rom->fully_verified)return -1;
    const T64VBoardBuffer regions[]={{rom,sizeof(*rom)},{rom->cache,rom->cache_size},
        {initial,sizeof(*initial)},{raw12,12*sizeof(*raw12)},
        {delivery,sizeof(*delivery)},{out,sizeof(*out)}};
    if(!t64v_board_buffers_disjoint(regions,6)||!initial_join(initial)||
       delivery->complete!=1||delivery->scratch!=initial->scratch_guest||
       initial->service.render.selector>1||delivery->payload!=
       initial->service.render.slot_address[initial->service.render.selector])return -1;
    T64VColdConstructM733 *next=calloc(1,sizeof(*next));
    if(!next)return T64V_ROM_ERR_MEMORY;
    next->owner=*initial;
    T64VColdSessionM613 *n=&next->owner;
    T64VBootWorkerM580 *w=&n->boot.worker;
    const T64VBootDeliveryM596 none={0};
    next->steps[0].before=next->steps[0].after=T64V_COLD_MENU_M613;
    int rc=t64v_boot_join_transition_m733(rom,&n->exchange,&n->boot.graph,w,
        &n->clock,raw12,n->worker_sp,&n->service,&none,&n->palette,&next->steps[0].menu);
    if(!rc)rc=publish_join(rom,n,raw12+4);
    if(!rc){
        next->steps[1].before=T64V_COLD_MENU_M613;
        next->steps[1].after=T64V_COLD_PUBLISHED_M613;
        rc=deliver_join(rom,n,raw12+8,delivery);
    }
    if(!rc){
        next->steps[2].before=T64V_COLD_PUBLISHED_M613;
        next->steps[2].after=T64V_COLD_LIVE_M613;
        *out=*next;
    }
    free(next);return rc;
}

static int live_join(T64VRom *rom,T64VColdSessionM613 *n,const T64VRawPad raw[4],
    const T64VBootDeliveryM596 *d,const T64VMultiStackM505 *stack,T64VColdReportM613 *out,
    int runtime,T64VLiveWorkspaceM673 *workspace)
{
    T64VBoardDisplayArenaM475 arena={n->arena,sizeof(n->arena),n->arena_cursor};
    T64VSingleSessionM546 session={&n->frame,&n->layout,&arena,&n->audio,&n->save};
    T64VColdReportM613 report={.before=n->state,.after=n->state};
    int rc=t64v_boot_join_dispatch_m748(rom,&session,&n->service,d,&n->clock,raw,stack,&report.live,
        workspace,runtime);
    if(!rc){n->arena_cursor=arena.cursor;*out=report;}
    return rc;
}

static int join_tick(T64VRom *rom,T64VColdSessionM613 *n,const T64VRawPad raw[4],
    const T64VBootDeliveryM596 *d,const T64VMultiStackM505 *stack,T64VColdReportM613 *out,
    int runtime,T64VLiveWorkspaceM673 *workspace)
{
    if(!rom||!rom->file||!rom->fully_verified)return -1;
    const T64VBoardBuffer r[]={{rom,sizeof(*rom)},{rom->cache,rom->cache_size},
        {n,sizeof(*n)},{raw,4*sizeof(*raw)},{d,sizeof(*d)},{stack,stack?sizeof(*stack):0},{out,sizeof(*out)}};
    if(!t64v_board_buffers_disjoint(r,7)||d->complete>1||
       (!d->complete&&(d->payload||d->scratch))||
       (d->complete&&(d->scratch!=n->scratch_guest||n->service.render.selector>1||
        d->payload!=n->service.render.slot_address[n->service.render.selector])))return -1;
    int count=t64v_read_be16(n->frame.setup.scene+4);
    /* The shared cold owner carries the graph through Game Mode, title
     * and attract after either a single-player or multiplayer game. */
    if(!stack&&(n->state==T64V_COLD_RETURNED_TITLE_M712||
       (n->state==T64V_COLD_LIVE_M613&&n->frame.worker.stop_pc==0x8001fa70U)))
        return workspace?t64v_cold_tick_workspace_m673(rom,n,raw,d,out,workspace):
            t64v_cold_tick_m613(rom,n,raw,d,out);
    const uint8_t *scene=n->frame.setup.scene;
    uint32_t pc=n->frame.worker.stop_pc;
    int switch_join=runtime&&count==1&&
        ((pc==0x8001fd18U&&t64v_join_setup_selected(scene)&&
          (uint16_t)t64v_read_be16(scene+44)<=1U)||
         (pc==0x80015104U&&t64v_board_join_start_scene(scene,1)));
    if(n->state==T64V_COLD_LIVE_M613&&(count>=2||switch_join))
        return live_join(rom,n,raw,d,stack,out,runtime,workspace);
    if(stack)return -1;
    T64VBootWorkerM580 *w=&n->boot.worker;
    const int phase=t64v_read_be16(w->scene+20);
    int joining=n->state==T64V_COLD_MENU_M613&&t64v_join_setup_selected(w->scene)&&
        t64v_read_be16(w->scene+44)==1;
    int constructing=joining&&t64v_read_be16(w->scene+22)==phase-1;
    int published=n->state==T64V_COLD_PUBLISHED_M613&&count>=2;
    if(!joining&&!published){
#ifdef T64V_BACKGROUND_SCHED_M899
        /* Ordinary single-player TV fallback normally has no workspace.
         * Only an explicitly bound delivery uses the workspace route. */
        if(runtime && n->state==T64V_COLD_LIVE_M613 && count==1 &&
           pc==0x800151b0U && d->complete &&
           t64v_live_workspace_prep_bound_m899(workspace))
            return t64v_cold_tick_workspace_m673(rom,n,raw,d,out,workspace);
#endif
        return t64v_cold_tick_m613(rom,n,raw,d,out);
    }
    if(n->audio.loader.disabled!=1||n->audio.resource.phase)return -1;
    T64VColdReportM613 report={.before=n->state,.after=n->state};
    if(joining&&!constructing){
        if(t64v_read_be16(w->scene+4)||t64v_read_be16(w->scene+22)!=phase)return -1;
        int rc=t64v_boot_join_transition_m733(rom,&n->exchange,&n->boot.graph,w,
            &n->clock,raw,n->worker_sp,&n->service,d,&n->palette,&report.menu);
        if(!rc)*out=report;
        return rc;
    }
    if(constructing&&d->complete)return -1;
    if(published&&!d->complete)return 1;
    T64VColdSessionM613 *next=malloc(sizeof(*next));if(!next)return T64V_ROM_ERR_MEMORY;
    *next=*n;
    int rc=constructing?publish_join(rom,next,raw):deliver_join(rom,next,raw,d);
    if(!rc){report.after=next->state;*n=*next;*out=report;}
    free(next);return rc;
}

int t64v_cold_join_tick_m744(T64VRom *rom,T64VColdSessionM613 *n,const T64VRawPad raw[4],
    const T64VBootDeliveryM596 *d,const T64VMultiStackM505 *stack,T64VColdReportM613 *out)
{
    return join_tick(rom,n,raw,d,stack,out,0,NULL);
}

int t64v_cold_join_runtime_tick_m745(T64VRom *rom,T64VColdSessionM613 *n,
    const T64VRawPad raw[4],const T64VBootDeliveryM596 *d,T64VColdReportM613 *out)
{
    return join_tick(rom,n,raw,d,NULL,out,1,NULL);
}

int t64v_cold_join_runtime_workspace_m748(T64VRom *rom,T64VColdSessionM613 *n,
    const T64VRawPad raw[4],const T64VBootDeliveryM596 *d,T64VColdReportM613 *out,
    T64VLiveWorkspaceM673 *workspace)
{
    return join_tick(rom,n,raw,d,NULL,out,1,workspace);
}
