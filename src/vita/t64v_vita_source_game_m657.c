#include "t64v_vita_source_game_m657.h"
#include "../../romloader/t64v_board_buffers_internal.h"
#include "../recovered/marked_rows.h"
#include <psp2/kernel/processmgr.h>
#include <string.h>
int t64v_vita_source_game_init_m657(T64VRom *rom,const uint8_t initial[32],T64VVitaSourceGameM657 *out)
{
    if(!rom||!rom->fully_verified)return -1;
    const T64VBoardBuffer rr[]={{rom,sizeof(*rom)},{rom->cache,rom->cache_size},{initial,32},{out,sizeof(*out)}};
    if(!t64v_board_buffers_disjoint(rr,4))return -1;
    T64VVitaSourceGameM657 n={0};
    if(t64v_board_assets_m649(rom,&n.assets))return -1;
    /* Optional existing normalized ROM cache. The authenticated static
       renderer/shape data fits the original 64KiB M556 window. Preserve
       caller's other cache and retain file-read fallback on allocation
       failure; no change to original ROM or save files. */
    if(!rom->cache)(void)t64v_rom_cache_range(rom,0x40000U,0x10000U);
    memcpy(n.text_scratch,initial,32);*out=n;return 0;
}
int t64v_vita_source_game_init_m667(T64VRom *rom,const uint8_t initial[32],T64VVitaSourceGameM657 *out)
{
    if(!rom)return -1;
    const T64VBoardBuffer rr[]={{rom,sizeof(*rom)},{rom->cache,rom->cache_size},{initial,32},{out,sizeof(*out)}};
    if(!t64v_board_buffers_disjoint(rr,4))return -1;
    T64VVitaSourceGameM657 n;
    if(t64v_vita_source_game_init_m657(rom,initial,&n))return -1;
    n.workspace=t64v_game_workspace_create_m667();
    if(!n.workspace)return -1;
    *out=n;return 0;
}
void t64v_vita_source_game_close_m667(T64VVitaSourceGameM657 *g)
{
    if(g){t64v_game_workspace_destroy_m667(g->workspace);memset(g,0,sizeof(*g));}
}
typedef struct {
    T64VColdGraphicsM623 *owner;
    T64VVitaSourceGameM657 *game;
    int handheld;
} Context;

static const uint8_t *rankings_background(const T64VColdSessionM613 *n,T64VRankingsRenderKeyM1000 *key)
{
    const uint8_t *s=n->frame.setup.scene;
    if(n->state!=T64V_COLD_LIVE_M613||n->frame.worker.stop_pc!=0x80015528U||
       t64v_read_be16(s+28)!=11||n->service.queued_resource||n->service.render.transition.gate.busy)
        return NULL;
    const int phase=t64v_read_be16(s+20);
    if(phase!=5&&phase!=7&&phase!=9)return NULL;
    const unsigned category=(unsigned)(phase-5)/2;
    const int mode=t64v_read_be16(s+52+2*category);
    if(mode<0||mode>2)return NULL;

    /* Only the rankings list, score text, and common decorations can
     * draw on this path. A visible board or secondary sprite can read
     * additional state and must use the normal renderer. */
    for(unsigned i=0;i<4;i++){
        const uint8_t *b=n->frame.slot.boards[i];
        if(b[788]&&(b[789]||t64v_read_be16(b+778)>=2))return NULL;
    }
    *key=(T64VRankingsRenderKeyM1000){.category=category,.mode=mode};
    memcpy(key->objects,s+72,sizeof key->objects);
    memcpy(key->palette,n->palette.prepare_output,sizeof key->palette);
    memcpy(key->scores,n->save.working+28+120*category+40*(unsigned)mode,sizeof key->scores);
    return t64v_boot_background_source_m724(&n->service);
}
#ifdef T64V_RENDER_TIMING_M911
static uint64_t render_clock_m911(void){return sceKernelGetProcessTimeWide();}
#endif
static int prepare(T64VRom *rom,T64VColdSessionM613 *n,T64VVitaColdLoopM614 *m,void *arg)
{
    Context *ctx=arg;T64VVitaSourceGameM657 *g=ctx->game;
    T64VVitaBootImageM597 *image=&m->graphics.image;
    const int cached=m->rankings_game==g&&g->rankings_owner==ctx->owner&&image->visible;
    m->rankings_game=NULL;
    m->graphics.visible=0;m->graphics.prepared=NULL;image->visible=0;
    if(n!=&ctx->owner->session||g->presented==UINT32_MAX)return -1;

    T64VRankingsRenderKeyM1000 key;
    /* The profiling builds measure a full render every time. */
#if defined(T64V_SURFACE_PHASE_M906) || defined(T64V_BACKDROP_REUSE_M905) || defined(T64V_UPLOAD_MEASURE_M917)
    const int profile=1;
#else
    const int profile=0;
#endif
    const uint8_t *background=ctx->handheld&&g->workspace&&!profile?rankings_background(n,&key):NULL;
    if(background&&cached&&!memcmp(&g->rankings_key,&key,sizeof key)&&
       !memcmp(m->scratch,background,T64V_BOOT_IMAGE_BYTES_M592)){
        /* vita2d resets its shared draw pool before drawing the frame. */
        vita2d_wait_rendering_done();
        image->visible=1;
        m->rankings_game=g;
        g->presented++;
        return 0;
    }

    T64VBoardSurfaceReportM656 r;
#ifndef T64V_RELEASE_CLEAN
    if(m->prep_profile.capture)
        m->prep_profile.timing.surface_begin=sceKernelGetProcessTimeWide();
#endif
    int rc;
#ifdef T64V_RENDER_TIMING_M911
    if(m->prep_profile.capture&&g->workspace)
        rc=t64v_game_surface_profiled_m906(rom,ctx->owner,&g->assets,g->text_scratch,t64v_vita_cold_pixels_m916(m),76800,&r,g->workspace,
            render_clock_m911,&m->render_sample.surface);
    else
#endif
    rc=g->workspace?
        t64v_game_surface_staged_m864(rom,ctx->owner,&g->assets,g->text_scratch,t64v_vita_cold_pixels_m916(m),76800,&r,g->workspace):
        t64v_game_surface_m662(rom,ctx->owner,&g->assets,g->text_scratch,m->scratch,t64v_vita_cold_pixels_m916(m),76800,&r);
#ifndef T64V_RELEASE_CLEAN
    if(m->prep_profile.capture){
        m->prep_profile.timing.surface_end=sceKernelGetProcessTimeWide();
        m->prep_profile.surface_measured=1;
    }
#endif
    if(rc)return rc;
    rc=t64v_vita_cold_upload_m657(m);if(rc)return rc;
    if(background){
        memcpy(m->scratch,background,T64V_BOOT_IMAGE_BYTES_M592);
        g->rankings_key=key;
        g->rankings_owner=ctx->owner;
        m->rankings_game=g;
    }
    g->last=r;memcpy(g->text_scratch,r.stream.scratch,32);g->presented++;return 0;
}
int t64v_vita_source_frame_present_m671(T64VRom *rom,T64VColdGraphicsM623 *owner,unsigned slot,uint64_t now,
    T64VVitaColdLoopM614 *m,T64VVitaSourceGameM657 *g,T64VVitaColdReportM614 *out,
    T64VPresentOverlayM671 overlay,void *overlay_ctx)
{
    if(!rom||!rom->fully_verified)return -1;
    const T64VBoardBuffer rr[]={{rom,sizeof(*rom)},{rom->cache,rom->cache_size},{owner,sizeof(*owner)},
        {m,sizeof(*m)},{g,sizeof(*g)},{out,sizeof(*out)}};
    if(!t64v_board_buffers_disjoint(rr,6)||owner->hook_mask!=15||!g->assets.ready||!m->mode_backdrop.ready)return -1;
    Context ctx={owner,g,1};
    return t64v_vita_cold_frame_present_m671(rom,&owner->session,slot,now,m,out,prepare,&ctx,overlay,overlay_ctx);
}

int t64v_vita_source_frame_m657(T64VRom *rom,T64VColdGraphicsM623 *owner,unsigned slot,uint64_t now,
    T64VVitaColdLoopM614 *m,T64VVitaSourceGameM657 *g,T64VVitaColdReportM614 *out)
{
    return t64v_vita_source_frame_present_m671(rom,owner,slot,now,m,g,out,NULL,NULL);
}

int t64v_vita_source_frame_tv_present_m746(T64VRom *rom,T64VColdGraphicsM623 *owner,unsigned report_slot,uint64_t now,
    T64VVitaColdLoopM614 *m,T64VVitaSourceGameM657 *g,T64VVitaColdReportM614 *out,
    T64VPresentOverlayM671 overlay,void *overlay_ctx)
{
    if(!rom||!rom->fully_verified)return -1;
    const T64VBoardBuffer rr[]={{rom,sizeof(*rom)},{rom->cache,rom->cache_size},{owner,sizeof(*owner)},
        {m,sizeof(*m)},{g,sizeof(*g)},{out,sizeof(*out)}};
    if(!t64v_board_buffers_disjoint(rr,6)||owner->hook_mask!=15||!g->assets.ready||
       !g->workspace||!m->mode_backdrop.ready)return -1;
    Context ctx={owner,g,0};
    return t64v_vita_cold_frame_join_present_m746(rom,&owner->session,report_slot,now,m,out,prepare,&ctx,overlay,overlay_ctx);
}
