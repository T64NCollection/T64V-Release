/* M842 opt-in original ROM effect bridge. This is deliberately included
 * only by cold_source_main_m671.c under T64V_READY_SOURCE_EFFECTS_M842.
 * The selected original soundtrack and the accepted M837 PCM output worker
 * remain the sole owner of music AND effects on the same main thread. */
#include "t64v_effect_bridge_m842.h"
#include "t64v_music_sample.h"
#ifdef T64V_SOURCE_FX_DIAGNOSTICS_M845
#include "t64v_vita_source_fx_diagnostic_m845.h"
static T64VSourceFxDiagnosticM845 scene_source_fx_diag_m845;
#endif

static T64VEffectBridgeM842 scene_source_fx_m842;
static T64VMusicBank scene_source_fx_bank_m842;
static uint8_t scene_source_fx_control_m842[T64V_MUSIC_BANK_CONTROL_MAX];
static bool scene_source_fx_ready_m842;
static unsigned scene_source_fx_errors_m842;
#ifdef T64V_PROGRESS_AUDIO_M966
#include "../../romloader/t64v_progress_audio_boundary_m966.h"
static bool scene_progress_ready_m966;
#endif
#ifdef T64V_ATTACK_AUDIO_M964
static bool scene_attack_ready_m964;
/* Independently verify every variant of the three additional groups.
 * A bad optional group disables only extra attack sounds. No ROM I/O
 * or speculative load in the live capture/queue path. */
static bool source_attack_check_m964(T64VRom *rom)
{
    const unsigned bits[]={6,10,11},bases[]={25,35,67},counts[]={4,32,4};
    bool ok=true;
    for(unsigned k=0;k<3;++k){
        unsigned bit=bits[k],base=bases[k],count=counts[k];
        if(scene_source_fx_m842.table.bases[bit]!=base||
           scene_source_fx_m842.table.moduli[bit]!=count)return false;
        for(unsigned i=0;i<count;++i)
            if(t64v_music_player_check_effect(rom,&scene_source_fx_bank_m842,
                         base+i,T64V_PCM_OUTPUT_RATE)!=1)ok=false;
    }
    return ok;
}
#endif
#ifdef T64V_RESULT_EFFECTS_M957
static bool scene_result_ready_m957;
#endif
#ifdef T64V_MENU_EFFECTS_M959
static bool scene_menu_ready_m959;
#ifdef T64V_MENU_EXTRA_M965
static bool scene_menu_extra_ready_m965;
#endif
#endif

static void source_fx_cancel_m842(void)
{
    if (scene_source_fx_ready_m842 && scene_source_fx_m842.armed) {
#ifdef T64V_SOURCE_FX_DIAGNOSTICS_M845
        /* End-of-round only: no diagnostic writes while playing,
         * and never change the output worker/voice decisions. */
        if (scene_source_fx_diag_m845.armed) {
            int status=t64v_source_fx_diag_save_m845(
                &scene_source_fx_diag_m845,
                "ux0:data/T64V/source-effects-m845.csv");
            if (status)
                fprintf(stderr, "M845 source effects diagnostic: %d\n", status);
        }
#endif
        (void)t64v_effect_bridge_round_m842(&scene_source_fx_m842, 0);
    }
}

static int source_fx_load_m842(T64VRom *rom)
{
#ifdef T64V_PROGRESS_AUDIO_M966
    scene_progress_ready_m966=false;
#endif
#ifdef T64V_ATTACK_AUDIO_M964
    scene_attack_ready_m964=false;
#endif
    int rc = t64v_rom_music_bank_read(rom, T64V_MUSIC_BANK_EFFECTS,
                  scene_source_fx_control_m842, sizeof scene_source_fx_control_m842,
                  &scene_source_fx_bank_m842);
    if (rc) return rc;
    rc = t64v_effect_bridge_open_m842(rom, &scene_source_fx_bank_m842,
                                     &scene_source_fx_m842);
    if (rc) return rc;
    /* Bounds/voice validation outside the render owner: M842 has
     * 16 original records; opt-in M844 adds source-marked row groups
     * 16..23, not a guessed sample for any local line count. */
#ifdef T64V_READY_LINE_CLEAR_EFFECTS_M844
    for (unsigned ordinal = 0; ordinal < 24; ++ordinal) {
#else
    for (unsigned ordinal = 0; ordinal < 16; ++ordinal) {
#endif
        rc = t64v_music_player_check_effect(rom, &scene_source_fx_bank_m842,
                                             ordinal, T64V_PCM_OUTPUT_RATE);
        if (rc != 1) return rc ? rc : T64V_ROM_ERR_BOUND;
    }
#ifdef T64V_RESULT_EFFECTS_M957
    scene_result_ready_m957=false;
    bool result_valid=true;
    for(unsigned ordinal=33;ordinal<=34;++ordinal){
        rc=t64v_music_player_check_effect(rom,&scene_source_fx_bank_m842,
                                          ordinal,T64V_PCM_OUTPUT_RATE);
        if(rc!=1)result_valid=false;
    }
#endif
#ifdef T64V_MENU_EFFECTS_M959
    scene_menu_ready_m959=false;
#ifdef T64V_MENU_EXTRA_M965
    scene_menu_extra_ready_m965=false;
    bool extra_valid=scene_source_fx_m842.table.bases[6]==25&&
        scene_source_fx_m842.table.moduli[6]==4&&scene_source_fx_m842.table.bases[14]==74&&
        scene_source_fx_m842.table.moduli[14]==8;
    for(unsigned ordinal=25;ordinal<=81;++ordinal){
        if(ordinal>28&&ordinal<74)continue;
        if(t64v_music_player_check_effect(rom,&scene_source_fx_bank_m842,ordinal,T64V_PCM_OUTPUT_RATE)!=1)
            extra_valid=false;
    }
#endif
    bool menu_valid=true;
    for(unsigned ordinal=24;ordinal<=70;++ordinal){
        if(ordinal>24&&ordinal<35)continue;
        rc=t64v_music_player_check_effect(rom,&scene_source_fx_bank_m842,
                                         ordinal,T64V_PCM_OUTPUT_RATE);
        if(rc!=1)menu_valid=false;
    }
#endif
#ifdef T64V_ATTACK_AUDIO_M964
    const bool attack_valid=source_attack_check_m964(rom);
#endif
#ifdef T64V_PROGRESS_AUDIO_M966
    bool progress_valid=scene_source_fx_m842.table.bases[7]==29&&
        scene_source_fx_m842.table.moduli[7]==4&&scene_source_fx_m842.table.bases[12]==71&&
        scene_source_fx_m842.table.moduli[12]==1;
    for(unsigned i=29;i<=71;++i){
        if(i>32&&i<71)continue;
        if(t64v_music_player_check_effect(rom,&scene_source_fx_bank_m842,i,T64V_PCM_OUTPUT_RATE)!=1)
            progress_valid=false;
    }
#endif
    /* Prefetch original effect waveforms once, before game PCM starts.
     * A failed cache disables this optional SFX path rather than
     * risking the M835-era ROM read stalls. */
#ifdef T64V_RESULT_EFFECTS_M957
    rc=t64v_music_effect_sample_cache_prepare_m838(rom);
    scene_result_ready_m957=!rc&&result_valid;
#ifdef T64V_PROGRESS_AUDIO_M966
    scene_progress_ready_m966=!rc&&progress_valid;
#endif
#ifdef T64V_ATTACK_AUDIO_M964
    scene_attack_ready_m964=!rc&&attack_valid;
#endif
#ifdef T64V_MENU_EFFECTS_M959
    scene_menu_ready_m959=!rc&&menu_valid;
#ifdef T64V_MENU_EXTRA_M965
    scene_menu_extra_ready_m965=!rc&&extra_valid;
#endif
#endif
    return rc;
#else
    return t64v_music_effect_sample_cache_prepare_m838(rom);
#endif
}

static void source_fx_drain_m842(void)
{
    for (unsigned i = 0; i < 8; ++i) {
        T64VEffectRequestM842 pending;
        int rc = t64v_effect_bridge_peek_m842(&scene_source_fx_m842, &pending);
        if (rc <= 0) break;
        rc = t64v_vita_music_session_play_effect(&scene_music,
            &scene_source_fx_bank_m842, pending.record,
            pending.level, pending.pan, pending.priority);
#ifdef T64V_SOURCE_FX_DIAGNOSTICS_M845
        t64v_source_fx_diag_play_m845(&scene_source_fx_diag_m845,
                                      pending.record, rc,
                                      T64V_VITA_MUSIC_EFFECT_DEFERRED);
#endif
        if (rc == T64V_VITA_MUSIC_EFFECT_DEFERRED)
            break; /* Never consume a deferred effect. */
        if (rc <= 0) {
            ++scene_source_fx_errors_m842;
            if (rc < 0)
                fprintf(stderr, "Source SFX %u: %d\n", pending.record, rc);
        }
        (void)t64v_effect_bridge_consume_m842(&scene_source_fx_m842);
    }
}

/* Stage EVERY committed source tick separately and drain bounded records
 * to the EXISTING music player. Defer on an unfinished render block;
 * drop after other input/player failures and keep music uninterrupted. */
static void source_fx_service_m842(const T64VVitaColdReportM614 *report)
{
    if (!scene_source_fx_ready_m842 || !scene_source_fx_m842.armed)
        return;
    /* Only successfully committed full presentation reports may enter
     * the audio owner. An incomplete frame can contain stale diagnostic
     * event fields, which must never trigger a sound. */
    if (!report->completed)
        return;
    if (report->original_effect_overflow) {
#ifdef T64V_SOURCE_FX_DIAGNOSTICS_M845
        scene_source_fx_diag_m845.report_overflows +=
            report->original_effect_overflow;
#endif
        (void)t64v_effect_bridge_suspend_m842(&scene_source_fx_m842);
        ++scene_source_fx_errors_m842;
        return;
    }
    for (unsigned i = 0; i < report->original_effect_count; ++i) {
#ifdef T64V_PROGRESS_AUDIO_M966
        const uint32_t mask=report->original_effect_events[i]&T64V_SINGLE_AUDIO_MASK_M966;
        int rc=scene_progress_ready_m966&&(mask&T64V_PROGRESS_EXTRA_MASK_M966)?
            t64v_effect_bridge_stage_progress_m966(&scene_source_fx_m842,mask):
            t64v_effect_bridge_stage_m842(&scene_source_fx_m842,report->original_effect_events[i],1,1,0);
#else
        int rc = t64v_effect_bridge_stage_m842(&scene_source_fx_m842,
                          report->original_effect_events[i], 1, 1, 0);
#endif
#ifdef T64V_SOURCE_FX_DIAGNOSTICS_M845
        t64v_source_fx_diag_source_m845(&scene_source_fx_diag_m845,
                                        report->original_effect_events[i], rc);
#endif
        if (rc) {
            ++scene_source_fx_errors_m842;
            if (rc < 0)
                fprintf(stderr, "Source SFX stage: %d\n", rc);
        }
    }
    source_fx_drain_m842();
}
