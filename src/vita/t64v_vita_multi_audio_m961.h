/* Explicit READY admission for regular, Giga and Bio multiplayer.
 * The existing shared session and effect bridge are reused. This
 * wrapper never opens a second player/port, and delegates retirement
 * and all other contexts to the unchanged M959/M957/READY services. */
#include "t64v_vita_multi_capture_m961.h"
enum { MULTI_IDLE_M961,MULTI_WAIT_M961,MULTI_PLAY_M961,MULTI_BLOCKED_M961 };
enum { MULTI_WAIT_LIMIT_M961=60,MULTI_PENDING_LIMIT_M961=8 };

static void multi_suspend_m961(SceneMusicRequest *request)
{
    if(scene_source_fx_m842.armed&&scene_source_fx_m842.count)
        (void)t64v_effect_bridge_suspend_m842(&scene_source_fx_m842);
    request->multi_pending_age_m961=0;
}
static void multi_release_m961(SceneMusicRequest *request,unsigned phase)
{
    /* The previous owner may still retain a port; existing menu/result
     * service must finish it, including a pending result event. */
    if(request->multi_phase_m961==MULTI_PLAY_M961){
        source_fx_cancel_m842();
        request->track=T64V_MUSIC_SEQUENCE_COUNT_M782;
        request->attempt=SCENE_MUSIC_REQUEST_DONE;
    }
    request->multi_phase_m961=phase;
    request->multi_pending_age_m961=0;
}
static bool multi_report_m961(const T64VVitaColdReportM614 *r)
{
    if(r->update_status||r->draw_status||r->telemetry_status<0||
       r->multi_conflict_m961||r->multi_retired_m961||
       r->multi_count_m961>8||r->multi_count_m961>r->completed)return false;
    for(unsigned i=0;i<r->multi_count_m961;++i)
#ifdef T64V_ATTACK_AUDIO_M964
        if(!r->multi_events_m961[i]||(r->multi_events_m961[i]&~T64V_MULTI_EFFECT_MASK_M964))return false;
#else
        if(!r->multi_events_m961[i]||(r->multi_events_m961[i]&~UINT32_C(31)))return false;
#endif
    return true;
}
static void service_scene_music(T64VRom *source,const T64VColdSessionM613 *session,
                    const T64VVitaColdReportM614 *report,SceneMusicRequest *request)
{
    const T64VMultiAudioSnapshotM960 a=multi_snapshot_m961(session);
    const bool scope=multi_scope_m961(a,multi_dead_m961(session));
    const bool valid=multi_report_m961(report);
    const bool same=scope&&a.phase==request->multi_scene_m998&&
        a.roster==request->multi_roster_m961&&a.choice==request->multi_choice_m961
#ifdef T64V_SURVIVOR_AUDIO_M962
        &&!(request->multi_dead_m962&~a.eliminated)
#endif
        ;
    if(request->multi_phase_m961!=MULTI_IDLE_M961&&(!same||report->multi_retired_m961)){
        /* Do not restart an active round after scope loss or a catch-up
         * frame that retired it. Only a future actual READY can arm. */
        multi_release_m961(request,scope?MULTI_BLOCKED_M961:MULTI_IDLE_M961);
        if(scope){
            request->multi_roster_m961=a.roster;request->multi_choice_m961=a.choice;
            request->multi_scene_m998=a.phase;
        }
    }
    if(request->multi_phase_m961==MULTI_IDLE_M961&&scope&&!a.eliminated&&valid&&report->completed&&
       report->multi_start_m961==a.roster&&report->multi_choice_m961==a.choice&&
       scene_source_fx_ready_m842){
        request->multi_phase_m961=MULTI_WAIT_M961;
        request->multi_roster_m961=a.roster;request->multi_choice_m961=a.choice;
        request->multi_scene_m998=a.phase;
        request->multi_wait_m961=0;
#ifdef T64V_SURVIVOR_AUDIO_M962
        request->multi_dead_m962=0;
#endif
    }
    if(request->multi_phase_m961==MULTI_IDLE_M961||request->multi_phase_m961==MULTI_BLOCKED_M961){
        service_menu_music_m961(source,session,report,request);
        return;
    }
#ifdef T64V_SURVIVOR_AUDIO_M962
    /* Track monotonic elimination across presentations as well as
     * individual source ticks. A valid loss is not a new music owner. */
    request->multi_dead_m962=a.eliminated;
#endif
    if(request->multi_phase_m961==MULTI_WAIT_M961){
        /* No new start from an incomplete presentation or after an
         * expired READY latch. Old owners close through M959/M957. */
        if(!valid||!scene_source_fx_ready_m842||++request->multi_wait_m961>MULTI_WAIT_LIMIT_M961){
            multi_release_m961(request,MULTI_BLOCKED_M961);
            service_menu_music_m961(source,session,report,request);
            return;
        }
        if(report->menu_join_phase_m999||scene_music.selection.player.rom||scene_music.stream||
           request->menu_owned_m959||
           request->result_phase_m957!=RESULT_IDLE_M957){
            service_menu_music_m961(source,session,report,request);
            if(scene_music.selection.player.rom||scene_music.stream||request->menu_owned_m959||
               request->result_phase_m957!=RESULT_IDLE_M957)return;
        }
        if(a.pause)return;
        source_fx_cancel_m842();
        reset_scene_music();
        unsigned track=a.phase==9?10U:a.phase==7?11U:12U;
        int rc=T64V_ROM_ERR_BOUND;
        if(!(request->disabled_tracks&(UINT32_C(1)<<track)))
            rc=t64v_vita_music_session_select(&scene_music,source,&scene_bank,track,SCENE_MUSIC_TEMPO_US);
        if(rc){
            /* Optional music failure: one clean effects-only selection,
             * not repeated I/O retry or a guessed replacement track. */
            reset_scene_music();track=T64V_MUSIC_EFFECTS_ONLY_TRACK_M843;
            rc=t64v_vita_music_session_effects_only_m843(&scene_music,source,&scene_bank,SCENE_MUSIC_TEMPO_US);
        }
        if(rc||t64v_effect_bridge_round_m842(&scene_source_fx_m842,1)){
            source_fx_cancel_m842();reset_scene_music();
            multi_release_m961(request,MULTI_BLOCKED_M961);
            return;
        }
        /* Do not append multiplayer measurements to the established
         * single-player M835/M837 profile. Actual device timing is
         * a separate follow-up; no change to those log owners. */
        request->track=track;request->attempt=SCENE_MUSIC_REQUEST_DONE;
        request->multi_phase_m961=MULTI_PLAY_M961;
        request->multi_pending_age_m961=0;
    }
    if(!valid||a.pause||report->multi_suspended_m961){
        multi_suspend_m961(request);
        return;
    }
    if(!scene_source_fx_ready_m842||!scene_source_fx_m842.armed||
       scene_music.selection.player.rom!=source||scene_music.closing){
        multi_release_m961(request,MULTI_BLOCKED_M961);
        service_menu_music_m961(source,session,report,request);
        return;
    }
    if(scene_source_fx_m842.count&&++request->multi_pending_age_m961>=MULTI_PENDING_LIMIT_M961)
        multi_suspend_m961(request);
    for(unsigned i=0;i<report->multi_count_m961;++i){
        uint32_t mask=report->multi_events_m961[i];
#ifdef T64V_ATTACK_AUDIO_M964
        if(!scene_attack_ready_m964)mask&=31U;
        if(!mask)continue;
        int rc=(mask&T64V_ATTACK_EXTRA_MASK_M963)?
            t64v_effect_bridge_stage_attack_m964(&scene_source_fx_m842,mask):
            t64v_effect_bridge_stage_multi_m961(&scene_source_fx_m842,mask);
#else
        int rc=t64v_effect_bridge_stage_multi_m961(&scene_source_fx_m842,mask);
#endif
        if(rc){
            /* Bound stale requests under overload; keep music alive. */
            multi_suspend_m961(request);++scene_source_fx_errors_m842;break;
        }
    }
    source_fx_drain_m842();
    if(!scene_source_fx_m842.count)request->multi_pending_age_m961=0;
    if(request->track==T64V_MUSIC_EFFECTS_ONLY_TRACK_M843&&
       !scene_music.stream&&!scene_music.selection.player.next_order)return;
    int rc=t64v_vita_music_session_service(&scene_music);
    if(rc<0){
        /* Fail closed for this round rather than continually restarting
         * a broken port or replaying already submitted music/effects. */
        multi_release_m961(request,MULTI_BLOCKED_M961);
        service_menu_music_m961(source,session,report,request);
    }
}
