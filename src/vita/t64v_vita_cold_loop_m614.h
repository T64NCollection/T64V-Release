#ifndef T64V_VITA_COLD_LOOP_M614_H
#define T64V_VITA_COLD_LOOP_M614_H
#include "../platform/t64v_cold_graphics_m623.h"
#include "t64v_vita_boot_game_m612.h"
#include "t64v_vita_boot_setup_m604.h"
#include "t64v_vita_boot_menu_m602.h"
#include "../platform/t64v_title_surface_m627.h"
#include "../platform/t64v_mode_backdrop_m629.h"
#include "../../include/t64v_timing.h"
#include "../../include/t64v_runtime_telemetry.h"
#include "../platform/t64v_frame_profile_m677.h"
#include "../platform/t64v_join_menu_m730.h"
#ifdef T64V_ATTACK_CONTROLS_M963
#include "t64v_vita_session_pads_m553.h"
#endif
#ifdef T64V_FRAME_HITCH_M848
#include "../platform/t64v_frame_hitch_m848.h"
#endif
#ifdef T64V_RENDER_TIMING_M911
#include "../platform/t64v_render_timing_m911.h"
#endif
#ifdef T64V_BACKGROUND_SCHED_M899
#include "../platform/t64v_background_schedule_m899.h"
#endif
#ifdef T64V_UPLOAD_MEASURE_M917
#include "../platform/t64v_upload_measure_m917.h"
#endif
typedef struct {
    T64VClock clock;
    T64VRuntimeTelemetry telemetry;
    T64VFrameProfileM677 profile;
    struct {
        T64VPrepTimingM749 timing;
        unsigned capture,surface_measured,wait_measured;
    } prep_profile;
#ifdef T64V_RENDER_TIMING_M911
    T64VRenderSampleM911 render_sample;
#endif
    T64VSessionMenuAssetsM566 menu;
    T64VTitleAssetsM627 title;
    T64VModeBackdropM629 mode_backdrop;
    T64VSetupMenuAssetsM571 setup;
    T64VReadyAssetsM577 ready;
    /* Authenticated multiplayer join records, allocated only on first use. */
    T64VJoinMenuAssetsM730 *join_menu;
    T64VVitaBootGameM612 graphics;
    T64VSessionRectsM557 rects;
#ifdef T64V_ALIGNED_UPLOAD_M916
    /* Keep normal object alignment and allocation. At most 15 words
     * precede the aligned image. No stored pointer or extra copy. */
    uint32_t scratch[76800],pixels_storage_m916[76800+15];
#else
    uint32_t scratch[76800],pixels[76800];
#endif
    /* Only valid between adjacent successful setup menu frames.
     * While set, scratch holds the exact BE16 background used for the texture. */
    vita2d_texture *setup_texture;
    /* While set, the adjacent rankings frame owns the texture and scratch
     * holds its original background bytes. */
    const struct T64VVitaSourceGameM657 *rankings_game;
    struct {
        unsigned stage;
        T64VSetupRenderRequestM570 select;
        T64VSettingsRenderM574 settings;
        T64VReadyKeyM577 music;
    } setup_request,setup_candidate;
    int terminal;
    unsigned launcher_ui,bio_reverse;
    T64VLiveWorkspaceM673 *updates;
    T64VMenuWorkspaceM675 *menu_updates;
#ifdef T64V_ATTACK_CONTROLS_M963
    T64VVitaAttackControlsM963 attack_controls;
#endif
#ifdef T64V_BACKGROUND_SCHED_M899
    T64VBackgroundScheduleM899 background_schedule;
#endif
#ifdef T64V_UPLOAD_MEASURE_M917
    T64VUploadMeasureM917 upload_measure_m917;
#endif
} T64VVitaColdLoopM614;
/* The caller owns this object at its final address; the returned pixel
 * span is private to that object. As with its other resources, an active
 * loop must not be moved/copied. The initializer copies an unpublished,
 * zero-pixel temporary, so no live pixel payload or pointer is moved. */
static inline uint32_t *t64v_vita_cold_pixels_m916(T64VVitaColdLoopM614 *m)
{
#ifdef T64V_ALIGNED_UPLOAD_M916
    _Static_assert(sizeof(uint32_t)==4 && _Alignof(uint32_t)>=4,
        "M916 requires ordinary four-byte word alignment");
    size_t skip=((64U-((uintptr_t)m->pixels_storage_m916&63U))&63U)/4U;
    return m->pixels_storage_m916+skip;
#else
    return m->pixels;
#endif
}

typedef struct {
    T64VFrameStep schedule;
    T64VColdReportM613 last;
    uint32_t attempted,completed;
    int update_status,draw_status,telemetry_status;
    /* The mapped sample from the failed simulation tick, when polling succeeded. */
    T64VRawPad failed_pad;
    int failed_pad_valid;
    unsigned options_requested;
#ifdef T64V_FRAME_HITCH_M848
    T64VPresentTimesM848 present_times;
    unsigned background_deliveries;
#ifdef T64V_HEADROOM_M904
    unsigned headroom_eligible;
#ifdef T64V_RENDER_TIMING_M911
    T64VRenderSampleM911 render_sample;
#endif
#endif
#endif
#if defined(T64V_TV_AUDIO_CHECK) || defined(T64V_SCENE_MUSIC_EFFECTS)
    /* Cue bits observed at successful source-game ticks in the presented frame. */
    unsigned audio_cues;
#endif
#ifdef T64V_READY_SOURCE_EFFECTS_M842
    /* Each successful game tick retains its own ORIGINAL filtered event
     * mask. Do not merge with synthetic ROUND/LINE/Game Over snapshots;
     * these are distinct source-authenticated source-event channels.
     * Fixed bound prevents unbounded per-frame event memory/latency. */
    uint32_t original_effect_events[8];
    unsigned original_effect_count, original_effect_overflow;
#endif
#ifdef T64V_RESULT_EFFECTS_M957
    uint32_t original_result_m957;
    unsigned original_result_conflict_m957;
#endif
#ifdef T64V_MENU_EFFECTS_M959
    uint32_t menu_events_m959[8];
    unsigned menu_count_m959,menu_conflict_m959,menu_retired_m959;
    unsigned menu_join_phase_m999;
#endif
#ifdef T64V_MULTI_AUDIO_M961
    uint32_t multi_events_m961[8];
    unsigned multi_count_m961,multi_start_m961,multi_choice_m961;
    unsigned multi_suspended_m961,multi_retired_m961,multi_conflict_m961;
#endif
} T64VVitaColdReportM614;
/* The launcher owns the modal. The same guard scopes the shortcut hint and
 * the simulation input handoff, including the live worker's latched pads. */
static inline int t64v_vita_options_selected_m989(const T64VColdSessionM613 *n)
{
    if(n->service.queued_resource||n->service.render.transition.gate.busy)
        return 0;
    const uint8_t *scene;
    if(n->state==T64V_COLD_MENU_M613||n->state==T64V_COLD_RETURNED_TITLE_M712)
        scene=n->boot.worker.scene;
    else if(n->state==T64V_COLD_LIVE_M613&&n->frame.worker.stop_pc==0x8001fa70U)
        scene=n->frame.setup.scene;
    else
        return 0;
    return t64v_read_be16(scene+20)==4&&t64v_read_be16(scene+22)==4&&
        t64v_read_be16(scene+24)==4&&t64v_read_be16(scene+40)==3;
}

static inline int t64v_vita_solo_player_select_m990(const T64VColdSessionM613 *n)
{
    const uint8_t *scene;
    if(n->state==T64V_COLD_MENU_M613)
        scene=n->boot.worker.scene;
    else if(n->state==T64V_COLD_LIVE_M613&&n->frame.worker.stop_pc==0x8001fd18U)
        scene=n->frame.setup.scene;
    else
        return 0;
    return t64v_read_be16(scene+40)==1&&t64v_read_be16(scene+20)==8&&
        t64v_read_be16(scene+44)==0;
}

void t64v_vita_set_bio_reverse_m989(T64VColdSessionM613 *,unsigned);

/* Caller owns vita2d init/fini, ROM, owner and this heap/static object.
 * hz is a developer simulation rate, NOT measured source VI cadence. */
int t64v_vita_cold_loop_init_m614(T64VRom *,unsigned,uint64_t,T64VVitaColdLoopM614 *);
/* Source glyph atlas is taken from the already-initialized resident owner. */
int t64v_vita_cold_loop_init_m624(T64VRom *,const T64VColdGraphicsM623 *,unsigned,uint64_t,T64VVitaColdLoopM614 *);
int t64v_vita_cold_frame_m614(T64VRom *,T64VColdSessionM613 *,unsigned,
    uint64_t,T64VVitaColdLoopM614 *,T64VVitaColdReportM614 *);
/* Shared scheduler for the explicit source graphics path. Legacy callers
 * keep the original developer rectangles. Hook prepares the image only. */
typedef int (*T64VGamePrepareM657)(T64VRom *,T64VColdSessionM613 *,T64VVitaColdLoopM614 *,void *);
int t64v_vita_cold_frame_hook_m657(T64VRom *,T64VColdSessionM613 *,unsigned,uint64_t,
    T64VVitaColdLoopM614 *,T64VVitaColdReportM614 *,T64VGamePrepareM657,void *);
int t64v_vita_cold_upload_m657(T64VVitaColdLoopM614 *);
/* Developer presentation overlay, invoked inside the same drawing scope
 * after the image, before swap. No extra simulation tick or presentation. */
typedef void (*T64VPresentOverlayM671)(const T64VVitaColdLoopM614 *,const T64VColdSessionM613 *,void *);
int t64v_vita_cold_frame_present_m671(T64VRom *,T64VColdSessionM613 *,unsigned,uint64_t,
    T64VVitaColdLoopM614 *,T64VVitaColdReportM614 *,T64VGamePrepareM657,void *,T64VPresentOverlayM671,void *);
/* Explicit TV route: physical ports 1..4 retain their N64 slots. The caller
 * selects this route; the local launcher keeps M671. report_slot selects only
 * the sample retained on a failed tick and never changes input routing. */
int t64v_vita_cold_frame_tv_present_m731(T64VRom *,T64VColdSessionM613 *,unsigned report_slot,uint64_t,
    T64VVitaColdLoopM614 *,T64VVitaColdReportM614 *,T64VGamePrepareM657,void *,T64VPresentOverlayM671,void *);
void t64v_vita_cold_loop_close_m614(T64VVitaColdLoopM614 *);
/* Explicit semantic multiplayer TV route. As for M671, update status
 * and draw status are separate; a completed update is not rolled back
 * by a presentation failure. Caller handles terminal/report cleanup. */
int t64v_vita_cold_frame_join_present_m746(T64VRom *,T64VColdSessionM613 *,unsigned,uint64_t,
    T64VVitaColdLoopM614 *,T64VVitaColdReportM614 *,T64VGamePrepareM657,void *,
    T64VPresentOverlayM671,void *);
#endif
