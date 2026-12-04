/* M959 owns only the M958 verified menu bits. The existing scene_music
 * object and worker are shared with M957 and the M952 READY service.
 * A report is consumed exactly once by the launcher after presentation.
 * No bit is synthesized from buttons, and repeated valid reports from
 * distinct source ticks retain original cyclic selection. */
#include "t64v_vita_menu_capture_m959.h"

enum { MENU_PENDING_LIMIT_M959=8,MENU_IDLE_LIMIT_M959=30,MENU_READY_TAIL_LIMIT_M992=36 };
/* Confirm records finish within 36 blocks at the native output rate.
 * Reserve these blocks for a confirmation that commits a round. */
enum { MUSIC_CONFIRM_BLOCKS_M994=36 };
static bool menu_record_m959(unsigned n)
{
#ifdef T64V_MENU_EXTRA_M965
    if(scene_menu_extra_ready_m965&&((n>=25&&n<=28)||(n>=74&&n<=81)))return true;
#endif
    return n==24||(n>=35&&n<=70);
}
static void menu_pop_m959(SceneMusicRequest *r)
{
    --r->menu_pending_m959;
    memmove(r->menu_queue_m959,r->menu_queue_m959+1,
        r->menu_pending_m959*sizeof r->menu_queue_m959[0]);
    memmove(r->menu_age_m959,r->menu_age_m959+1,r->menu_pending_m959);
}
static int menu_stage_m959(SceneMusicRequest *r,const uint32_t *events,unsigned event_count,
                           unsigned completed)
{
    if(event_count>8||event_count>completed)
        return -1;
    uint8_t counters[T64V_EFFECT_EVENT_CHANNELS_M839];
    memcpy(counters,r->menu_counters_m959,sizeof counters);
    T64VEffectRequestM842 pending[16];
    unsigned count=0;
    for(unsigned i=0;i<event_count;++i){
        uint32_t mask=events[i];
#ifdef T64V_MENU_EXTRA_M965
        if(mask==0x40U||mask==0x4000U){
            if(!scene_menu_extra_ready_m965)continue;
        }else
#endif
        if(mask!=0x20U&&mask!=0x400U&&mask!=0x800U&&mask!=0xc00U)return -1;
        T64VEffectEventPlanM839 plan;
        if(t64v_effect_event_plan_m839(&scene_source_fx_m842.table,counters,
                T64V_ORIGINAL_EFFECT_HANDLES_M841,mask,0,&plan)||
           !plan.record_count||plan.record_count>16-count)return -1;
        for(unsigned j=0;j<plan.record_count;++j){
            unsigned n=plan.record_slots[j];float gain;
            memcpy(&gain,&plan.gain_bits[j],sizeof gain);
            if(!menu_record_m959(n)||n>=scene_source_fx_m842.handles.registered||
               scene_source_fx_m842.handles.sound_ordinal[n]!=n||
               scene_source_fx_m842.handles.original_initial_handle[n]!=(int16_t)n||
               !(gain>0.0f&&gain<=1.0f))return -1;
            pending[count++]=(T64VEffectRequestM842){.record=n,
                .level=(unsigned)(gain*127.0f+0.5f),.pan=64,.priority=5};
        }
        memcpy(counters,plan.counters,sizeof counters);
    }
    /* Advance counters once per validated observed request, even if a
     * saturated local queue drops playback. This is menu-subset source
     * cycling, not the original full global mixer counter history. */
    memcpy(r->menu_counters_m959,counters,sizeof counters);
    if(count>16-r->menu_pending_m959){
        r->menu_pending_m959=0;
        return 1;
    }
    memcpy(r->menu_queue_m959+r->menu_pending_m959,pending,count*sizeof pending[0]);
    memset(r->menu_age_m959+r->menu_pending_m959,0,count);
    r->menu_pending_m959+=count;
    return 0;
}
static bool music_choice_committed_m994(const T64VColdSessionM613 *session,
    const T64VVitaColdReportM614 *report)
{
    if(session->state!=T64V_COLD_MENU_M613||!report->menu_count_m959||
       report->menu_count_m959>8)
        return false;
    const uint8_t *s=session->boot.worker.scene;
    const int phase=t64v_read_be16(s+20);
    return (phase==6||phase==8||phase==10)&&t64v_read_be16(s+42)==3&&
        t64v_read_be16(s+44)==3&&t64v_read_be16(s+22)==phase-1&&
        t64v_read_be16(s+24)==phase-1&&
        (report->menu_events_m959[report->menu_count_m959-1]&0x800U);
}

static int service_menu_pcm_m994(bool buffer_confirm)
{
    const unsigned queue=scene_music.queue_blocks,render=scene_music.render_blocks;
    if(buffer_confirm)
        scene_music.queue_blocks=scene_music.render_blocks=MUSIC_CONFIRM_BLOCKS_M994;
    const int rc=t64v_vita_music_session_service(&scene_music);
    scene_music.queue_blocks=queue;
    scene_music.render_blocks=render;
    return rc;
}

/* Keep the sound already playing when Music Select hands off to solo
 * READY. Queued menu requests have already been discarded. */
static bool service_ready_menu_tail_m992(T64VRom *source,const T64VColdSessionM613 *session,
    const T64VVitaColdReportM614 *report,SceneMusicRequest *request)
{
    if(!request->menu_owned_m959||request->menu_closing_m959||
       !scene_menu_ready_m959||!scene_source_fx_ready_m842||
       report->update_status||report->draw_status||report->telemetry_status<0||
       report->menu_conflict_m959||
       !(request->menu_ready_steps_m992||report->menu_retired_m959))
        return false;
    const bool rendering=result_voice_live_m957();
    const int queued=scene_music.stream?t64v_vita_pcm_stream_queued_frames(scene_music.stream):0;
    if(queued<0||(!rendering&&queued<T64V_PCM_STREAM_BLOCK_FRAMES))
        return false;

    const uint8_t *s=session->frame.setup.scene;
    if(t64v_read_be16(s+4)!=1||t64v_read_be16(s+70))
        return false;
    const uint32_t pc=session->frame.worker.stop_pc;
    if(session->state==T64V_COLD_PUBLISHED_M613||
       (session->state==T64V_COLD_LIVE_M613&&(pc==0x80015104U||pc==0x80015150U))){
        if(++request->menu_ready_steps_m992>MENU_READY_TAIL_LIMIT_M992)
            return false;
        return !rendering||t64v_vita_music_session_service(&scene_music)>=0;
    }

    const unsigned track=scene_track(session,request->track);
    const bool enabled=track<T64V_MUSIC_SEQUENCE_COUNT_M782&&
                       !(request->disabled_tracks&(UINT32_C(1)<<track));
    if(!(enabled||track==T64V_MUSIC_EFFECTS_ONLY_TRACK_M843)||
       !(request->menu_ready_steps_m992||report->last.live.tick.from_pc==0x80015150U))
        return false;

    /* A quick READY confirmation switches the existing effects-only
     * player to the chosen track. The sequence switch retains effects. */
    request->menu_owned_m959=false;
    request->menu_ready_steps_m992=request->menu_idle_m959=0;
    request->track=T64V_MUSIC_EFFECTS_ONLY_TRACK_M843;
    service_result_music_m959(source,session,report,request);
    return true;
}

static void service_scene_music(T64VRom *source,const T64VColdSessionM613 *session,
             const T64VVitaColdReportM614 *report,SceneMusicRequest *request)
{
    const bool valid=scene_menu_ready_m959&&scene_source_fx_ready_m842&&
        !report->update_status&&!report->draw_status&&report->telemetry_status>=0&&
        !report->menu_conflict_m959;
    const bool join_confirm=valid&&report->completed&&
        menu_join_round_m999(session,report->menu_join_phase_m999);
    if(join_confirm){
        /* Prioritize this transition cue over navigation waiting in FIFO.
         * The same cue may also be present in the ordinary cold report. */
        request->menu_pending_m959=0;
        request->menu_join_phase_m999=report->menu_join_phase_m999;
        if(!scene_music.closing)request->menu_closing_m959=false;
    }else if(request->menu_join_phase_m999&&
             (!valid||!menu_join_round_m999(session,request->menu_join_phase_m999))){
        request->menu_pending_m959=0;
        request->menu_join_phase_m999=0;
    }
    const bool eligible=valid&&(request->menu_join_phase_m999||
        (!report->menu_retired_m959&&menu_context_m959(session)));
    if(!eligible){
        request->menu_pending_m959=0;
        if(service_ready_menu_tail_m992(source,session,report,request))return;
        if(request->menu_owned_m959)request->menu_closing_m959=true;
    }
    request->menu_ready_steps_m992=0;
    if(request->menu_closing_m959){
        request->menu_pending_m959=0;
        /* Finish any PCM already submitted before closing this owner. */
        if(scene_music.stream&&t64v_vita_pcm_stream_queued_frames(scene_music.stream)>=
                                  T64V_PCM_STREAM_BLOCK_FRAMES)return;
        (void)t64v_vita_music_session_finish(&scene_music);
        if(scene_music.stream)return;
        reset_scene_music();
        request->menu_owned_m959=request->menu_closing_m959=false;
        request->menu_idle_m959=request->menu_join_phase_m999=0;
        if(!eligible)service_result_music_m959(source,session,report,request);
        /* Drop current menu report if cleanup was still pending. */
        return;
    }
    if(!eligible){
        service_result_music_m959(source,session,report,request);
        return;
    }
    for(unsigned i=0;i<request->menu_pending_m959;++i)++request->menu_age_m959[i];
    while(request->menu_pending_m959&&request->menu_age_m959[0]>=MENU_PENDING_LIMIT_M959)
        menu_pop_m959(request);
    const uint32_t confirmed=0x800U;
    const uint32_t *events=join_confirm?&confirmed:report->menu_events_m959;
    const unsigned count=join_confirm?1:report->menu_count_m959;
    if(menu_stage_m959(request,events,count,report->completed)<0){
        request->menu_pending_m959=0;
        if(request->menu_owned_m959)request->menu_closing_m959=true;
        return;
    }
    if(!request->menu_owned_m959){
        /* Let the old result or gameplay owner close using its exact
         * previous rules, including music profiles. Do not create a
         * second port or reuse a READY player's cyclic counters. */
        service_result_music_m959(source,session,report,request);
        if(!request->menu_pending_m959||scene_music.stream||scene_music.selection.player.rom||
           request->result_phase_m957!=RESULT_IDLE_M957)return;
        reset_scene_music();
        if(t64v_vita_music_session_effects_only_m843(&scene_music,source,&scene_bank,
                                                  SCENE_MUSIC_TEMPO_US)){
            reset_scene_music();request->menu_pending_m959=0;return;
        }
        request->menu_owned_m959=true;
    }
    /* At most eight requests per service. A partial render block defers
     * the oldest request, never changes FIFO order or re-stages it. */
    bool buffer_confirm=false;
    for(unsigned i=0;i<8&&request->menu_pending_m959;++i){
        T64VEffectRequestM842 p=request->menu_queue_m959[0];
        int rc=t64v_vita_music_session_play_effect(&scene_music,&scene_source_fx_bank_m842,
                                                  p.record,p.level,p.pan,p.priority);
        if(rc==T64V_VITA_MUSIC_EFFECT_DEFERRED)break;
        menu_pop_m959(request);
        if(rc<0){request->menu_pending_m959=0;request->menu_closing_m959=true;return;}
        if(rc==1&&!request->menu_pending_m959&&p.record>=67&&p.record<=70)
            buffer_confirm=music_choice_committed_m994(session,report);
    }
    if(request->menu_pending_m959||result_voice_live_m957())request->menu_idle_m959=0;
    else if(++request->menu_idle_m959>=MENU_IDLE_LIMIT_M959){
        request->menu_closing_m959=true;
        return;
    }
    /* Do not create an idle port for a rejected/deferred first cue. */
    if(!scene_music.stream&&!scene_music.selection.player.next_order)return;
    if(service_menu_pcm_m994(buffer_confirm||request->menu_join_phase_m999)<0){
        request->menu_pending_m959=0;request->menu_closing_m959=true;
    }
    if(!request->menu_pending_m959&&!result_voice_live_m957())
        request->menu_join_phase_m999=0;
}
