/* Included only by the launcher after its existing READY service.
 * One producer, one scene_music object, at most one worker. First
 * retire the departing READY session normally (including profiles),
 * then play the authenticated result record on an effects-only clock.
 * The result window is deliberately limited to the verified countdown.
 * Do not create music in multiplayer, synthesize a cue on entry or
 * replay a pending cue on retry/cancel/exit. */
#include "t64v_vita_result_capture_m957.h"

enum { RESULT_IDLE_M957,RESULT_WAIT_M957,RESULT_PLAY_M957,
       RESULT_DRAIN_M957,RESULT_DONE_M957 };
/* Bound pending admission separately from playback. At 60 Hz the
 * winner cue itself needs about 117 output periods; a shared 120-call
 * limit truncated it under ordinary transient queue backpressure.
 * Source result countdown remains the primary lifetime boundary. */
enum { RESULT_WAIT_LIMIT_M957=60,RESULT_PLAY_LIMIT_M957=360 };

static bool result_voice_live_m957(void)
{
    const T64VMusicPlayer *p=&scene_music.selection.player;
    for(unsigned i=0;i<T64V_PCM_MIX_MAX_PANNED_VOICES;i++)
        if(p->voices[i].active||p->handoffs[i].frame)return true;
    return p->block_frames!=0;
}

static void service_scene_music(T64VRom *source,const T64VColdSessionM613 *session,
        const T64VVitaColdReportM614 *report,SceneMusicRequest *request)
{
    const uint32_t bit=report->original_result_m957;
    const bool valid_report=!report->update_status&&
        !report->draw_status&&report->telemetry_status>=0&&
        !report->original_result_conflict_m957;
    bool in_result=result_context_m957(session,request->result_bit_m957);
    if(request->result_phase_m957==RESULT_IDLE_M957&&scene_result_ready_m957&&
       scene_source_fx_ready_m842&&valid_report&&report->completed&&result_context_m957(session,bit)){
        uint8_t counters[T64V_EFFECT_EVENT_CHANNELS_M839]={0};
        T64VEffectEventPlanM839 plan;
        int rc=t64v_effect_event_plan_m839(&scene_source_fx_m842.table,counters,
            T64V_ORIGINAL_EFFECT_HANDLES_M841,bit,0,&plan);
        const unsigned expected=bit==0x100U?33U:34U;
        if(!rc&&plan.record_count==1&&plan.record_slots[0]==expected&&
           scene_source_fx_m842.handles.registered>expected&&
           scene_source_fx_m842.handles.sound_ordinal[expected]==expected&&
           scene_source_fx_m842.handles.original_initial_handle[expected]==(int16_t)expected){
            float gain;memcpy(&gain,&plan.gain_bits[0],sizeof gain);
            if(gain>0.0f&&gain<=1.0f){
                request->result_bit_m957=bit;
                request->result_record_m957=expected;
                request->result_level_m957=(unsigned)(gain*127.0f+0.5f);
                request->result_phase_m957=RESULT_WAIT_M957;
                request->result_steps_m957=0;
                in_result=true;
            }
        }
    }
    if(request->result_phase_m957==RESULT_IDLE_M957){
        service_ready_music_m957(source,session,report,request);
        return;
    }

    /* WAIT owns no new result audio yet. Keep old close behavior;
     * even on a slow worker never start another until it is released. */
    if(request->result_phase_m957==RESULT_WAIT_M957){
        if(!in_result||!valid_report||++request->result_steps_m957>RESULT_WAIT_LIMIT_M957){
            request->result_phase_m957=in_result?RESULT_DONE_M957:RESULT_IDLE_M957;
            service_ready_music_m957(source,session,report,request);
            return;
        }
        service_ready_music_m957(source,session,report,request);
        if(scene_music.selection.player.rom||scene_music.stream)return;
        reset_scene_music();
        int rc=t64v_vita_music_session_effects_only_m843(&scene_music,source,
                                         &scene_bank,SCENE_MUSIC_TEMPO_US);
        if(!rc)rc=t64v_vita_music_session_play_effect(&scene_music,
            &scene_source_fx_bank_m842,request->result_record_m957,
            request->result_level_m957,64,5);
        /* A fresh empty owner has no partial render block. Do not
         * repeatedly submit after a failed or deferred start. */
        if(rc!=1){
            reset_scene_music();
            request->result_phase_m957=RESULT_DONE_M957;
            return;
        }
        request->result_steps_m957=0;
        request->result_phase_m957=RESULT_PLAY_M957;
    }
    if(request->result_phase_m957==RESULT_PLAY_M957){
        if(!in_result||!valid_report||++request->result_steps_m957>RESULT_PLAY_LIMIT_M957||
           !result_voice_live_m957())
            request->result_phase_m957=RESULT_DRAIN_M957;
        else {
            int rc=t64v_vita_music_session_service(&scene_music);
            if(rc<0)request->result_phase_m957=RESULT_DRAIN_M957;
            return;
        }
    }
    if(request->result_phase_m957==RESULT_DRAIN_M957){
        if(scene_music.stream&&t64v_vita_pcm_stream_queued_frames(scene_music.stream)>=
                                   T64V_PCM_STREAM_BLOCK_FRAMES)return;
        (void)t64v_vita_music_session_finish(&scene_music);
        if(scene_music.stream)return;
        reset_scene_music();
        request->result_phase_m957=RESULT_DONE_M957;
    }
    if(request->result_phase_m957==RESULT_DONE_M957){
        /* Retain the one-shot latch during the same countdown, even
         * if a caller repeats an old report. Drain any previous READY
         * owner if WAIT timed out before it could close. */
        if(in_result){
            if(scene_music.selection.player.rom)
                service_ready_music_m957(source,session,report,request);
            return;
        }
        request->result_phase_m957=RESULT_IDLE_M957;
        request->result_bit_m957=0;
        service_ready_music_m957(source,session,report,request);
    }
}
