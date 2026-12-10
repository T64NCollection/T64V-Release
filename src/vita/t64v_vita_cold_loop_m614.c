#include "t64v_vita_cold_loop_m614.h"
#include "../../romloader/t64v_join_setup_internal.h"
#ifdef T64V_PROGRESS_AUDIO_M966
#include "t64v_vita_progress_capture_m966.h"
#endif
#ifdef T64V_MULTI_AUDIO_M961
#include "t64v_vita_multi_capture_m961.h"
#endif
#ifdef T64V_MENU_EFFECTS_M959
#include "t64v_vita_menu_capture_m959.h"
#endif
#ifdef T64V_RESULT_EFFECTS_M957
#include "t64v_vita_result_capture_m957.h"
#endif
#if defined(T64V_TV_AUDIO_CHECK) || defined(T64V_SCENE_MUSIC_EFFECTS)
#include "t64v_vita_game_audio_m779.h"
#endif
#include "t64v_vita_session_pads_m553.h"
#include "t64v_vita_session_poll_tv_m728.h"
#include "../platform/t64v_cold_construct_m733.h"
#include "../../romloader/t64v_board_buffers_internal.h"
#include "../recovered/marked_rows.h"
#include "../recovered/scene_data_word_encode.h"
#include "../recovered/scene_data_word_transform.h"
#include <psp2/kernel/processmgr.h>
#include "../platform/t64v_menu_surface_upload_m442.h"
#include <stdlib.h>
#include <string.h>
static int loop_init(T64VRom *rom,const T64VColdGraphicsM623 *g,unsigned hz,uint64_t now,T64VVitaColdLoopM614 *m)
{
    if(!rom||!m||m->graphics.image.texture)return -1;
    const T64VBoardBuffer r[]={{rom,sizeof(*rom)},{rom->cache,rom->cache_size},{m,sizeof(*m)},{g,g?sizeof(*g):0}};
    if(!t64v_board_buffers_disjoint(r,4)|| (g&&(g->hook_mask!=15U||g->session.state!=T64V_COLD_MENU_M613)))return -1;
    T64VVitaColdLoopM614 *n=calloc(1,sizeof(*n));if(!n)return T64V_ROM_ERR_MEMORY;
    int rc=t64v_clock_init(&n->clock,hz,now);
    if(!rc)rc=t64v_telemetry_init(&n->telemetry,now);
#ifndef T64V_RELEASE_CLEAN
    if(!rc)rc=t64v_frame_profile_init_m677(&n->profile,now);
#endif
    if(!rc)rc=g?t64v_session_menu_assets_tiles_m624(rom,g->c_data.large,&n->menu):t64v_session_menu_assets_m566(rom,&n->menu);
    if(!rc)rc=t64v_title_assets_m627(rom,&n->menu,&n->title);
    if(!rc&&g)rc=t64v_mode_backdrop_assets_m629(rom,g,&n->mode_backdrop);
    if(!rc)rc=t64v_setup_menu_assets_m571(rom,&n->setup);
    if(!rc)rc=t64v_ready_assets_m577(rom,&n->ready);
    if(!rc&&g){
        n->updates=t64v_live_workspace_create_m673();
        n->menu_updates=t64v_menu_workspace_create_m675();
        if(!n->updates||!n->menu_updates)rc=T64V_ROM_ERR_MEMORY;
    }
    if(!rc)rc=t64v_vita_boot_game_init_m612(&n->graphics);
    if(rc){t64v_live_workspace_destroy_m673(n->updates);t64v_menu_workspace_destroy_m675(n->menu_updates);}
#ifdef T64V_BACKGROUND_SCHED_M899
    if(!rc && n->updates)t64v_background_schedule_init_m899(&n->background_schedule,rom);
#endif
    if(!rc)*m=*n;
    free(n);return rc;
}
int t64v_vita_cold_loop_init_m614(T64VRom *rom,unsigned hz,uint64_t now,T64VVitaColdLoopM614 *m)
{
    return loop_init(rom,NULL,hz,now,m);
}
int t64v_vita_cold_loop_init_m624(T64VRom *rom,const T64VColdGraphicsM623 *g,unsigned hz,uint64_t now,T64VVitaColdLoopM614 *m)
{
    if(!g)return -1;
    return loop_init(rom,g,hz,now,m);
}
#ifdef T64V_UPLOAD_MEASURE_M917
#include <psp2/kernel/sysmem.h>
static uint32_t upload_memory_type_m917(void *dst,size_t bytes)
{
    SceKernelMemBlockInfo info={.size=sizeof(info)};
    if(sceKernelGetMemBlockInfoByRange(dst,bytes,&info)<0||
       info.type!=SCE_KERNEL_MEMBLOCK_TYPE_USER_CDRAM_RW||
       (info.access&(SCE_KERNEL_MEMORY_ACCESS_R|SCE_KERNEL_MEMORY_ACCESS_W))!=
           (SCE_KERNEL_MEMORY_ACCESS_R|SCE_KERNEL_MEMORY_ACCESS_W))return 0;
    uintptr_t base=(uintptr_t)info.mappedBase,p=(uintptr_t)dst;
    return base&&info.mappedSize>=bytes&&p>=base&&p-base<=info.mappedSize-bytes?
        (uint32_t)info.type:0;
}
static unsigned upload_silence_m917(const T64VColdSessionM613 *n)
{
    return n->state==T64V_COLD_LIVE_M613&&n->frame.worker.stop_pc==0x800151b0U?
        t64v_upload_silence_m917(n->frame.setup.scene):0;
}
static int upload_ordinary_m917(const T64VColdSessionM613 *n)
{
    return upload_silence_m917(n)&&!n->service.queued_resource&&!n->service.render.transition.gate.busy&&
        t64v_upload_ordinary_m917(n->frame.setup.scene);
}
#endif
int t64v_vita_cold_upload_m657(T64VVitaColdLoopM614 *m)
{
    T64VVitaBootImageM597 *image=&m->graphics.image;
    m->setup_texture=NULL;
    vita2d_texture *t=image->texture;
    if(!t||vita2d_texture_get_width(t)!=320||vita2d_texture_get_height(t)!=240||
       vita2d_texture_get_format(t)!=SCE_GXM_TEXTURE_FORMAT_A8B8G8R8)return -1;
    size_t stride=vita2d_texture_get_stride(t);
    if(stride<1280||stride>UINT32_MAX/240U)return -1;
    void *dst=vita2d_texture_get_datap(t);
    const T64VBoardBuffer r[]={{m,sizeof(*m)},{dst,stride*240U}};
    if(!t64v_board_buffers_disjoint(r,2))return -1;
#ifdef T64V_UPLOAD_MEASURE_M917
    T64VUploadMeasureM917 *probe=&m->upload_measure_m917;
    if(probe->request){
        /* Texture allocation is owned for the entire loop lifetime.
         * Query mapped range once; every sampled upload rechecks the
         * identical source, destination, stride and actual alignment. */
        uint32_t type=probe->bound?probe->memory_type:upload_memory_type_m917(dst,stride*240U);
        if(!t64v_upload_bind_m917(probe,t64v_vita_cold_pixels_m916(m),dst,stride,type))
            probe->wait_begin=sceKernelGetProcessTimeWide();
    }
#endif
#ifndef T64V_RELEASE_CLEAN
    if(m->prep_profile.capture)
        m->prep_profile.timing.wait_begin=sceKernelGetProcessTimeWide();
#endif
    vita2d_wait_rendering_done();
#ifdef T64V_UPLOAD_MEASURE_M917
    if(probe->request)probe->wait_end=sceKernelGetProcessTimeWide();
#endif
#ifndef T64V_RELEASE_CLEAN
    if(m->prep_profile.capture){
        m->prep_profile.timing.wait_end=sceKernelGetProcessTimeWide();
        m->prep_profile.wait_measured=1;
    }
#endif
#ifdef T64V_RENDER_TIMING_M911
    if(m->prep_profile.capture)m->render_sample.upload_begin=sceKernelGetProcessTimeWide();
#endif
#ifdef T64V_UPLOAD_MEASURE_M917
    if(probe->request){
        probe->copy_begin=sceKernelGetProcessTimeWide();
        int rc=t64v_menu_surface_upload_measured_m917(dst,stride*240U,stride,
            t64v_vita_cold_pixels_m916(m),76800,320,320,240,probe->request-1U,&probe->route);
        probe->copy_end=sceKernelGetProcessTimeWide();
        if(rc)return rc;
    }else
#endif
    if(t64v_menu_surface_upload_m442(dst,stride*240U,stride,t64v_vita_cold_pixels_m916(m),76800,320,320,240))return -1;
#ifdef T64V_RENDER_TIMING_M911
    if(m->prep_profile.capture){
        m->render_sample.upload_end=sceKernelGetProcessTimeWide();
        if(m->prep_profile.surface_measured&&m->prep_profile.wait_measured&&m->render_sample.surface.valid==1){
            m->render_sample.prep=m->prep_profile.timing;
            m->render_sample.valid=1;
        }
    }
#endif
    image->visible=1;return 0;
}
static int prepare_setup(T64VRom *rom,T64VVitaColdLoopM614 *m,const T64VBootWorkerM580 *w,
    const T64VBootServiceM596 *s,vita2d_texture *previous,int tv)
{
    T64VVitaBootImageM597 *image=&m->graphics.image;
    if(t64v_read_be16(w->scene+42)==1&&t64v_join_setup_selected(w->scene)){
        /* Every slot contributes to this screen. Keep it uncached until a
         * complete multiplayer key has its own evidence. */
        image->visible=0;
        if(!m->join_menu){
            T64VJoinMenuAssetsM730 *assets=malloc(sizeof(*assets));
            if(!assets)return T64V_ROM_ERR_MEMORY;
            int rc=t64v_join_menu_assets_m730(rom,assets);
            if(rc){free(assets);return rc;}
            m->join_menu=assets;
        }
        int rc=t64v_boot_join_surface_m730(&m->menu,&m->setup,m->join_menu,w,s,
            m->scratch,t64v_vita_cold_pixels_m916(m),T64V_ORIGINAL_MENU_PIXELS);
        return rc?rc:t64v_vita_cold_upload_m657(m);
    }
    /* Reuse an uploaded setup texture only if every source draw argument
     * and every background byte still matches. The three request types
     * carry all visible values; no scene timers are used as cache keys. */
    const uint8_t *background=NULL;
    int stage=t64v_read_be16(w->scene+42);
    memset(&m->setup_candidate,0,sizeof(m->setup_candidate));
    m->setup_candidate.stage=(unsigned)stage;
    int decoded=-1;
    if(stage==0||stage==1)
        decoded=t64v_original_setup_render_request_m570(w->scene,sizeof(w->scene),&m->setup_candidate.select);
    else if(stage==2)
        decoded=t64v_original_settings_render_m574(w->scene,sizeof(w->scene),&m->setup_candidate.settings);
    else if(stage==3)
        decoded=t64v_ready_key_m577(w->scene,sizeof(w->scene),&m->setup_candidate.music);
    if(!s->render.transition.gate.busy&&!decoded)
        background=t64v_boot_background_source_m724(s);
    if(background && previous && previous==image->texture && image->visible &&
       !memcmp(&m->setup_candidate,&m->setup_request,sizeof(m->setup_request)) &&
       !memcmp(background,m->scratch,T64V_BOOT_IMAGE_BYTES_M592)){
        /* A cache hit skips the upload fence. The draw pool is still reused
         * by the next frame, including any prompt or FPS overlay. */
        if(tv==2)vita2d_wait_rendering_done();
        m->setup_texture=previous;
        return 0;
    }

    int rc=t64v_vita_boot_setup_prepare_m604(image,&m->menu,&m->setup,&m->ready,w,
        s,m->scratch,t64v_vita_cold_pixels_m916(m),T64V_ORIGINAL_MENU_PIXELS);
    if(!rc && background){
        memcpy(m->scratch,background,T64V_BOOT_IMAGE_BYTES_M592);
        m->setup_request=m->setup_candidate;
        m->setup_texture=image->texture;
    }
    return rc;
}
static int prepare(T64VRom *rom,T64VColdSessionM613 *n,T64VVitaColdLoopM614 *m,
    vita2d_texture *previous_setup,int tv)
{
    T64VVitaBootImageM597 *image=&m->graphics.image;
    if(n->state==T64V_COLD_LIVE_M613&&n->frame.worker.stop_pc==0x8001fa70U){
        T64VBootWorkerM580 view={0};
        memcpy(view.scene,n->frame.setup.scene,sizeof view.scene);
        view.output_pending=!!n->service.queued_resource;
        view.auxiliary_busy=n->service.render.transition.gate.busy;
        if(m->mode_backdrop.ready){
            image->visible=0;
            int rc=t64v_mode_surface_m629(&m->mode_backdrop,&m->menu,&view,&n->service,m->scratch,t64v_vita_cold_pixels_m916(m),76800);
            return rc?rc:t64v_vita_cold_upload_m657(m);
        }
        return t64v_vita_boot_menu_prepare_m602(image,&m->menu,&view,&n->service,m->scratch,t64v_vita_cold_pixels_m916(m),76800);
    }
    if(n->state==T64V_COLD_LIVE_M613&&n->frame.worker.stop_pc==0x8001fd18U){
        T64VBootWorkerM580 view={0};
        memcpy(view.scene,n->frame.setup.scene,sizeof view.scene);
        return prepare_setup(rom,m,&view,&n->service,previous_setup,tv);
    }
    if(n->state==T64V_COLD_MENU_M613||n->state==T64V_COLD_RETURNED_TITLE_M712){
        int phase=t64v_read_be16(n->boot.worker.scene+20);
        if(phase==3){
            image->visible=0;
            int rc=t64v_title_surface_m627(&m->title,&m->menu,&n->boot.worker,&n->service,m->scratch,t64v_vita_cold_pixels_m916(m),76800);
            if(rc)return rc;
            return t64v_vita_cold_upload_m657(m);
        }
        if(phase==4&&m->mode_backdrop.ready){
            image->visible=0;
            int rc=t64v_mode_surface_m629(&m->mode_backdrop,&m->menu,&n->boot.worker,&n->service,m->scratch,t64v_vita_cold_pixels_m916(m),76800);
            return rc?rc:t64v_vita_cold_upload_m657(m);
        }
        if(phase==4)return t64v_vita_boot_menu_prepare_m602(image,&m->menu,&n->boot.worker,
            &n->service,m->scratch,t64v_vita_cold_pixels_m916(m),76800);
        if(phase==6||phase==8||phase==10)return prepare_setup(rom,m,&n->boot.worker,&n->service,previous_setup,tv);
        return t64v_vita_boot_image_prepare_m597(image,&n->service);
    }
    if(n->state==T64V_COLD_PUBLISHED_M613||n->state==T64V_COLD_LIVE_M613){
        T64VSessionViewM552 v;
        if(t64v_session_view_m552(rom,&n->frame,&v))return -1;
        return t64v_vita_boot_game_prepare_m612(&m->graphics,rom,&n->frame,&n->service,0,v.height,1,&m->rects);
    }
    return -1;
}
#ifdef T64V_HEADROOM_M904
#include "../platform/t64v_background_headroom_m904.h"
static int headroom_ordinary(const T64VColdSessionM613 *n)
{
    return n->state==T64V_COLD_LIVE_M613 && n->frame.worker.stop_pc==0x800151b0U &&
        !n->service.queued_resource&&!n->service.render.transition.gate.busy&&
        t64v_headroom_scene_m904(n->frame.setup.scene);
}
#endif
void t64v_vita_set_bio_reverse_m989(T64VColdSessionM613 *n,unsigned enabled)
{
    enum { BIO_PIECE_SETTING=0x14c };
    const uint32_t reverse=enabled!=0;
    const int live=n->state==T64V_COLD_LIVE_M613||n->state==T64V_COLD_PUBLISHED_M613;
    uint8_t *scene=live?n->frame.setup.scene:n->boot.worker.scene;
    if(scene[BIO_PIECE_SETTING]==reverse)return;

    /* The producer's snapshot can precede the current worker scene.
     * Preserve its other words so dispatch and cold construction agree. */
    uint32_t *encoded=live?n->frame.graph.scene_input:n->exchange.encoded_scene;
    uint32_t words[T64V_ORIGINAL_SCENE_COMPOSED_FIRST_WORDS];
    const unsigned index=BIO_PIECE_SETTING/4;
    const uint32_t low_bytes=0x00ffffffU;
    (void)t64v_original_scene_data_word_transform(words,encoded,sizeof words,sizeof words/sizeof *words);
    words[index]=(words[index]&low_bytes)|(reverse<<24);
    (void)t64v_scene_data_word_encode(encoded,words,sizeof words,sizeof words/sizeof *words);
    if(live){
        uint32_t *output=n->frame.graph.scene_output;
        output[index]=(output[index]&low_bytes)|(reverse<<24);
    }
    scene[BIO_PIECE_SETTING]=(uint8_t)reverse;
}

/* Source menu rows map to the eight contiguous scene option bytes. Board
 * construction copies these bytes into each new board in original order.
 * Existing boards are intentionally untouched: when the Vita shortcut is
 * used in pause, the new gameplay settings take effect in the next round. */
void t64v_vita_set_original_options_m1001(T64VColdSessionM613 *n,uint32_t mask)
{
    enum { OPTION_BASE=0x150, OPTION_COUNT=8 };
    const int live=n->state==T64V_COLD_LIVE_M613||n->state==T64V_COLD_PUBLISHED_M613;
    uint8_t *scene=live?n->frame.setup.scene:n->boot.worker.scene;
    uint8_t values[OPTION_COUNT];
    for(unsigned i=0;i<OPTION_COUNT;i++)values[i]=(uint8_t)((mask>>i)&1U);
    if(!memcmp(scene+OPTION_BASE,values,sizeof values))return;

    uint32_t *encoded=live?n->frame.graph.scene_input:n->exchange.encoded_scene;
    uint32_t words[T64V_ORIGINAL_SCENE_COMPOSED_FIRST_WORDS];
    (void)t64v_original_scene_data_word_transform(words,encoded,sizeof words,sizeof words/sizeof *words);
    for(unsigned i=0;i<2;i++){
        const unsigned j=i*4;
        words[OPTION_BASE/4+i]=((uint32_t)values[j]<<24)|((uint32_t)values[j+1]<<16)|
            ((uint32_t)values[j+2]<<8)|values[j+3];
    }
    (void)t64v_scene_data_word_encode(encoded,words,sizeof words,sizeof words/sizeof *words);
    if(live){
        n->frame.graph.scene_output[OPTION_BASE/4]=words[OPTION_BASE/4];
        n->frame.graph.scene_output[OPTION_BASE/4+1]=words[OPTION_BASE/4+1];
    }
    memcpy(scene+OPTION_BASE,values,sizeof values);
}

static unsigned consume_menu_buttons(T64VColdSessionM613 *n,T64VRawPad raw[4],uint16_t mask)
{
    const int live=n->state==T64V_COLD_LIVE_M613;
    uint8_t *input=live?n->frame.setup.input:n->boot.worker.pads;
    unsigned latched=0,pressed=0;
    for(unsigned i=0;i<4;i++){
        uint8_t *pad=input+16U*i;
        const unsigned edge=(uint16_t)t64v_read_be16(pad+6);
        const unsigned repeat=(uint16_t)t64v_read_be16(pad+10);
        latched|=edge|repeat;
        if(!raw[i].error)pressed|=raw[i].button&~(uint16_t)t64v_read_be16(pad+4);
        raw[i].button&=(uint16_t)~mask;
        t64v_write_be16(pad+6,(int16_t)(edge&~mask));
        t64v_write_be16(pad+10,(int16_t)(repeat&~mask));
    }
    /* The live worker dispatches with its latched input. Keep the
     * parent copy and the saved aggregate in sync when we consume it. */
    if(live&&(latched&mask)){
        T64VMultiFrameM505 *frame=&n->frame;
        memcpy(frame->entry.parent.controller.controller_input64,input,64);
        frame->worker.flags_or&=~(uint32_t)mask;
    }
    return latched|pressed;
}

static int frame_present(T64VRom *rom,T64VColdSessionM613 *n,unsigned slot,uint64_t now,
    T64VVitaColdLoopM614 *m,T64VVitaColdReportM614 *out,T64VGamePrepareM657 hook,void *ctx,
    T64VPresentOverlayM671 overlay,void *overlay_ctx,int tv)
{
    if(!rom)return -1;
    const T64VBoardBuffer r[]={{rom,sizeof(*rom)},{rom->cache,rom->cache_size},{n,sizeof(*n)},{m,sizeof(*m)},{out,sizeof(*out)}};
    if(!t64v_board_buffers_disjoint(r,5)||slot>=4||!m->graphics.image.texture||
       !m->clock.simulation_hz||m->clock.simulation_hz>240||
       m->clock.debt_units>=1000000||now<m->clock.previous_us)return -1;
    T64VVitaColdReportM614 report={0};
#ifdef T64V_BACKGROUND_SCHED_M899
    m->background_schedule.frame=(T64VBackgroundFrameM900){0};
#endif
    if(m->terminal){report.update_status=m->terminal;report.draw_status=1;*out=report;return 1;}
#ifndef T64V_RELEASE_CLEAN
    uint64_t profile_start=sceKernelGetProcessTimeWide();
#endif
    report.schedule=t64v_clock_advance(&m->clock,now);
#ifdef T64V_UPLOAD_MEASURE_M917
    unsigned upload_before=hook?upload_silence_m917(n):0;
    unsigned upload_ordinary_before=upload_before&&report.schedule.simulation_ticks==1&&
        !report.schedule.discarded_ticks&&upload_ordinary_m917(n);
#endif
#ifdef T64V_HEADROOM_M904
    const unsigned headroom_before=report.schedule.simulation_ticks==1 &&
        !report.schedule.discarded_ticks && headroom_ordinary(n);
#endif
#if defined(T64V_TV_AUDIO_CHECK) || defined(T64V_SCENE_MUSIC_EFFECTS)
    const int report_audio = hook && tv != 1;
#endif
#ifdef T64V_FRAME_HITCH_M848
    unsigned background_deliveries = 0;
#endif
#ifdef T64V_BACKGROUND_SCHED_M899
    unsigned delivery_seen=0;
#endif
    for(unsigned i=0;i<report.schedule.simulation_ticks;i++){
        T64VRawPad raw[4];
#ifdef T64V_ATTACK_CONTROLS_M963
        int rc;
        if(tv){
            const T64VMultiAudioSnapshotM960 attack_context=multi_snapshot_m961(n);
            const unsigned eligible=multi_scope_m961(attack_context,multi_dead_m961(n))&&!attack_context.pause?
                attack_context.roster&~attack_context.eliminated:0;
            rc=t64v_vita_session_poll_tv_attack_m963(&m->attack_controls,eligible,raw);
        }else{
            rc=t64v_vita_session_poll_local_m553(slot,raw);
        }
#else
        int rc=tv?t64v_vita_session_poll_tv_m728(raw):t64v_vita_session_poll_local_m553(slot,raw);
#endif
        if(rc){m->terminal=rc;report.update_status=rc;break;}
        if(m->launcher_ui){
            enum { CONFIRM=0x9000U, BACK=0x4000U };
            t64v_vita_set_bio_reverse_m989(n,m->bio_reverse);
            t64v_vita_set_original_options_m1001(n,m->original_options);
            if(t64v_vita_options_selected_m989(n)){
                const unsigned flags=consume_menu_buttons(n,raw,CONFIRM);
                report.options_requested|=(flags&CONFIRM)&&!(flags&BACK);
            }
        }
        T64VBootDeliveryM596 delivery={0};
        if(n->service.queued_resource){
            if(n->service.render.selector>1){
                report.failed_pad=raw[slot];report.failed_pad_valid=1;
                m->terminal=-1;report.update_status=-1;break;
            }
            delivery=(T64VBootDeliveryM596){1,n->service.render.slot_address[n->service.render.selector],n->scratch_guest};
        }
#ifdef T64V_BACKGROUND_SCHED_M899
        const T64VBackgroundPrepM898 *armed=t64v_background_schedule_before_m899(
            &m->background_schedule,rom,n);
        delivery_seen |= delivery.complete;
        t64v_live_workspace_bind_prep_m899(m->updates,armed,
            m->background_schedule.session_generation);
#endif
        report.attempted++;
#if defined(T64V_TV_AUDIO_CHECK) || defined(T64V_SCENE_MUSIC_EFFECTS)
        T64VVitaAudioSnapshot audio_before = {0};
        if (report_audio)
            audio_before = t64v_vita_audio_snapshot(n);
#endif
#ifdef T64V_READY_SOURCE_EFFECTS_M842
#ifdef T64V_PROGRESS_AUDIO_M966
        const T64VProgressSnapshotM966 progress_before=progress_snapshot_m966(n);
#endif
        const uint8_t *source_scene_before = n->frame.setup.scene;
        const int source_effect_before = n->state == T64V_COLD_LIVE_M613 &&
            n->frame.worker.stop_pc == 0x800151b0U &&
            t64v_read_be16(source_scene_before + 4) == 1 &&
            t64v_read_be16(source_scene_before + 70) == 0;
#endif
#ifdef T64V_RESULT_EFFECTS_M957
        const T64VEffectResultBoundaryM956 result_before=result_before_m957(n);
#endif
#ifdef T64V_MENU_EFFECTS_M959
        const T64VEffectMenuBoundaryM958 menu_before=menu_before_m959(n);
        const unsigned join_phase=tv==2?menu_join_before_m999(n):0;
#ifdef T64V_MENU_EXTRA_M965
        const T64VMenuExtraSnapshotM965 extra_before=menu_extra_snapshot_m965(n);
#endif
#endif
#ifdef T64V_MULTI_AUDIO_M961
        const T64VMultiAudioSnapshotM960 multi_before=multi_snapshot_m961(n);
        const uint32_t dead_before=multi_dead_m961(n);
#endif
        /* Route 2 is explicitly opted in by the resident TV presenter.
         * Poll physical ports once, then pass the same sample to exactly
         * one semantic worker update. Never activate it in M671/M731. */
        rc=tv==2?t64v_cold_join_runtime_workspace_m748(rom,n,raw,&delivery,&report.last,m->updates):
            m->updates?t64v_cold_tick_workspaces_m675(rom,n,raw,&delivery,&report.last,m->updates,m->menu_updates):
            t64v_cold_tick_m613(rom,n,raw,&delivery,&report.last);
#ifdef T64V_BACKGROUND_SCHED_M899
        t64v_live_workspace_bind_prep_m899(m->updates,NULL,0);
        t64v_background_schedule_after_m899(&m->background_schedule,rom,n,
            delivery.complete,armed && !rc && report.last.live.deliveries==1,rc);
        delivery_seen |= !!n->service.queued_resource;
#endif
        if(rc){
            report.failed_pad=raw[slot];report.failed_pad_valid=1;
            m->terminal=rc;report.update_status=rc;break;
        }
        report.completed++;
#ifdef T64V_RESULT_EFFECTS_M957
        result_capture_m957(result_before,n,&report);
#endif
#ifdef T64V_MENU_EFFECTS_M959
#ifdef T64V_MENU_EXTRA_M965
        menu_capture_extra_m965(menu_before,extra_before,n,&report);
#else
        menu_capture_m959(menu_before,n,&report);
#endif
        menu_capture_join_m999(join_phase,n,&report);
#endif
#ifdef T64V_MULTI_AUDIO_M961
        multi_capture_m961(multi_before,dead_before,n,&report);
#endif
#ifdef T64V_FRAME_HITCH_M848
        background_deliveries += report.last.live.deliveries;
#endif
#if defined(T64V_TV_AUDIO_CHECK) || defined(T64V_SCENE_MUSIC_EFFECTS)
        if (report_audio)
            report.audio_cues |= t64v_vita_audio_events(audio_before, n);
#endif
#ifdef T64V_READY_SOURCE_EFFECTS_M842
        /* The source filtered_event comes from the COMMITTED per-tick
         * M611 report. Never synthesize it from input or total lines.
         * If the tick left gameplay, paused or changed player count,
         * do not trigger a trailing stale sound. */
        const uint8_t *source_scene_after = n->frame.setup.scene;
        if (source_effect_before && n->state == T64V_COLD_LIVE_M613 &&
            n->frame.worker.stop_pc == 0x800151b0U &&
            t64v_read_be16(source_scene_after + 4) == 1 &&
            t64v_read_be16(source_scene_after + 70) == 0 &&
            report.last.live.tick.from_pc == 0x800151b0U &&
            report.last.live.tick.next_pc == 0x800151b0U &&
            report.last.live.tick.filtered_event) {
            if (report.original_effect_count <
                sizeof report.original_effect_events /
                sizeof report.original_effect_events[0])
                report.original_effect_events[report.original_effect_count++] =
#ifdef T64V_PROGRESS_AUDIO_M966
                    progress_filter_m966(progress_before,n,&report.last.live.tick);
#else
                    report.last.live.tick.filtered_event;
#endif
            else
                ++report.original_effect_overflow;
        }
#endif
    }
#ifndef T64V_RELEASE_CLEAN
    uint64_t profile_update=sceKernelGetProcessTimeWide();
#endif
    int setup=n->state==T64V_COLD_LIVE_M613&&(n->frame.worker.stop_pc==0x8001fd18U||n->frame.worker.stop_pc==0x8001fa70U);
    int menu=n->state==T64V_COLD_MENU_M613||n->state==T64V_COLD_RETURNED_TITLE_M712;
    int source_game=hook&&!menu&&!setup;
#ifdef T64V_UPLOAD_MEASURE_M917
    if(!report.update_status)
        (void)t64v_upload_begin_m917(&m->upload_measure_m917,upload_before,
            source_game?upload_silence_m917(n):0,
            source_game&&upload_ordinary_before&&report.completed==1&&
            !report.last.live.deliveries&&upload_ordinary_m917(n));
    else t64v_upload_fail_m917(&m->upload_measure_m917);
#endif
    /* Every presenter shares this texture and may overwrite scratch.
     * Prepare can retain its adjacent setup or rankings frame. */
    if(!source_game||report.update_status)m->rankings_game=NULL;
    vita2d_texture *previous_setup=m->setup_texture;
    m->setup_texture=NULL;
#ifndef T64V_RELEASE_CLEAN
#ifdef T64V_RENDER_TIMING_M911
    memset(&m->render_sample,0,sizeof m->render_sample);
    m->prep_profile.capture=source_game&&!report.update_status;
#else
    m->prep_profile.capture=tv==2&&source_game&&!report.update_status;
#endif
    m->prep_profile.surface_measured=m->prep_profile.wait_measured=0;
#endif
    int ready=report.update_status?1:source_game?hook(rom,n,m,ctx):prepare(rom,n,m,previous_setup,tv);
    if(tv==2&&ready)vita2d_wait_rendering_done();
#ifndef T64V_RELEASE_CLEAN
    m->prep_profile.capture=0;
    uint64_t profile_prepare=sceKernelGetProcessTimeWide();
#endif
    vita2d_start_drawing();vita2d_clear_screen();
    report.draw_status=ready?ready:(menu||setup||source_game)?
        t64v_vita_boot_image_draw_m597(&m->graphics.image):t64v_vita_boot_game_draw_m612(&m->graphics);
    if(!report.draw_status&&overlay)overlay(m,n,overlay_ctx);
#ifndef T64V_RELEASE_CLEAN
    const T64VPrepTimingM749 *subphases=
#ifdef T64V_RENDER_TIMING_M911
        tv==2&& /* Preserve the existing overlay's TV-only subphase behavior. */
#endif
        !report.draw_status&&m->prep_profile.surface_measured&&
        m->prep_profile.wait_measured?&m->prep_profile.timing:NULL;
#endif
    vita2d_end_drawing();
#ifdef T64V_BACKGROUND_SCHED_M899
    /* Schedule only after one successful committed tick and draw. This
     * runs before swap and is included in the existing frame timing. */
    if(!report.update_status && !report.draw_status && report.completed==1){
        uint64_t begin=sceKernelGetProcessTimeWide();
        if(begin>=profile_start && t64v_background_schedule_slice_m899(
             &m->background_schedule,rom,n,report.schedule.simulation_ticks,
             report.schedule.discarded_ticks,delivery_seen,begin-profile_start)){
            uint64_t end=sceKernelGetProcessTimeWide();
            if(end>=begin)t64v_background_schedule_measure_m899(&m->background_schedule,end-begin);
        }
    }else if(report.update_status || report.draw_status)
        t64v_background_schedule_after_m899(&m->background_schedule,rom,n,0,0,-1);
#endif
#ifndef T64V_RELEASE_CLEAN
#ifdef T64V_FRAME_HITCH_M848
    uint64_t before_swap=sceKernelGetProcessTimeWide();
#else
    uint64_t before_swap=subphases?sceKernelGetProcessTimeWide():0;
#endif
#endif
    vita2d_swap_buffers();
    uint64_t profile_end=sceKernelGetProcessTimeWide();
#ifndef T64V_RELEASE_CLEAN
    int measured=t64v_frame_profile_sample_m762(&m->profile,profile_start,profile_update,profile_prepare,
        profile_end,subphases,subphases?&before_swap:NULL);
    if(measured<0&&subphases&&
       t64v_frame_profile_sample_m749(&m->profile,profile_start,profile_update,profile_prepare,profile_end,subphases)<0)
        (void)t64v_frame_profile_sample_m677(&m->profile,profile_start,profile_update,profile_prepare,profile_end);
#endif
    report.telemetry_status=t64v_telemetry_present(&m->telemetry,profile_end,
        report.schedule.simulation_ticks,report.attempted,report.completed,report.schedule.discarded_ticks);
#if defined(T64V_TV_AUDIO_CHECK) || defined(T64V_SCENE_MUSIC_EFFECTS)
    if (report.update_status || report.draw_status || report.telemetry_status < 0)
        report.audio_cues = 0;
    else if (report.audio_cues)
        report.audio_cues &= t64v_vita_audio_allowed(n);
#endif
#ifdef T64V_READY_SOURCE_EFFECTS_M842
    /* Never publish a completed event from a frame whose final display
     * or telemetry was rejected. A successful later frame begins with
     * an empty bounded capture array. */
    if (report.update_status || report.draw_status || report.telemetry_status < 0)
        report.original_effect_count = 0;
#ifdef T64V_PROGRESS_AUDIO_M966
    /* Extra cues must still belong to the current unpaused round
     * at final publish. Existing low-five behavior is unchanged. */
    const T64VProgressSnapshotM966 progress_final=progress_snapshot_m966(n);
    if(!t64v_progress_scope_m966(&progress_final))
        for(unsigned i=0;i<report.original_effect_count;++i)
            report.original_effect_events[i]&=~T64V_PROGRESS_EXTRA_MASK_M966;
#endif
#endif
#ifdef T64V_RESULT_EFFECTS_M957
    result_publish_m957(n,&report);
#endif
#ifdef T64V_MENU_EFFECTS_M959
    menu_publish_m959(n,&report);
#endif
#ifdef T64V_MULTI_AUDIO_M961
    multi_publish_m961(n,&report);
#endif
#ifdef T64V_FRAME_HITCH_M848
    if (!report.update_status && !report.draw_status && report.telemetry_status >= 0) {
        report.background_deliveries = background_deliveries;
#ifdef T64V_HEADROOM_M904
        report.headroom_eligible=headroom_before&&report.completed==1&&
            !background_deliveries&&headroom_ordinary(n);
#endif
        report.present_times = (T64VPresentTimesM848){
            .update_start = profile_start, .prepare_start = profile_update,
            .draw_start = profile_prepare, .swap_start = before_swap, .present_end = profile_end,
        };
#ifdef T64V_RENDER_TIMING_M911
        if(t64v_render_sample_valid_m911(&m->render_sample,&report.present_times))
            report.render_sample=m->render_sample;
#endif
    }
#endif
#ifdef T64V_UPLOAD_MEASURE_M917
    (void)t64v_upload_finish_m917(&m->upload_measure_m917,
        !report.update_status&&!report.draw_status&&report.telemetry_status>=0,
        profile_start,profile_update,profile_prepare,profile_end);
#endif
    *out=report;return report.update_status?1:0;
}
int t64v_vita_cold_frame_present_m671(T64VRom *rom,T64VColdSessionM613 *n,unsigned slot,uint64_t now,
    T64VVitaColdLoopM614 *m,T64VVitaColdReportM614 *out,T64VGamePrepareM657 hook,void *ctx,
    T64VPresentOverlayM671 overlay,void *overlay_ctx)
{
    return frame_present(rom,n,slot,now,m,out,hook,ctx,overlay,overlay_ctx,0);
}
int t64v_vita_cold_frame_tv_present_m731(T64VRom *rom,T64VColdSessionM613 *n,unsigned slot,uint64_t now,
    T64VVitaColdLoopM614 *m,T64VVitaColdReportM614 *out,T64VGamePrepareM657 hook,void *ctx,
    T64VPresentOverlayM671 overlay,void *overlay_ctx)
{
    return frame_present(rom,n,slot,now,m,out,hook,ctx,overlay,overlay_ctx,1);
}
int t64v_vita_cold_frame_hook_m657(T64VRom *rom,T64VColdSessionM613 *n,unsigned slot,uint64_t now,
    T64VVitaColdLoopM614 *m,T64VVitaColdReportM614 *out,T64VGamePrepareM657 hook,void *ctx)
{
    return t64v_vita_cold_frame_present_m671(rom,n,slot,now,m,out,hook,ctx,NULL,NULL);
}
int t64v_vita_cold_frame_m614(T64VRom *rom,T64VColdSessionM613 *n,unsigned slot,uint64_t now,
    T64VVitaColdLoopM614 *m,T64VVitaColdReportM614 *out)
{
    return t64v_vita_cold_frame_hook_m657(rom,n,slot,now,m,out,NULL,NULL);
}
void t64v_vita_cold_loop_close_m614(T64VVitaColdLoopM614 *m)
{
    if(!m)return;
#ifdef T64V_BACKGROUND_SCHED_M899
    t64v_background_schedule_close_m899(&m->background_schedule);
#endif
    t64v_live_workspace_destroy_m673(m->updates);
    t64v_menu_workspace_destroy_m675(m->menu_updates);
    free(m->join_menu);
    t64v_vita_boot_game_close_m612(&m->graphics);memset(m,0,sizeof(*m));
}

int t64v_vita_cold_frame_join_present_m746(T64VRom *rom,T64VColdSessionM613 *n,unsigned slot,uint64_t now,
    T64VVitaColdLoopM614 *m,T64VVitaColdReportM614 *out,T64VGamePrepareM657 hook,void *ctx,
    T64VPresentOverlayM671 overlay,void *overlay_ctx)
{
    if(!hook)return -1;
    return frame_present(rom,n,slot,now,m,out,hook,ctx,overlay,overlay_ctx,2);
}
