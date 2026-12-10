/* Explicit PRIVATE developer launcher for the recovered cold owner.
 * No shipped app-ID or VPK changes. No bundled game bytes. The current
 * Developer loop uses a 60Hz clock and source foreground with point sampling.
 * The opt-in audio check plays generated gameplay cues.
 * Unsupported updates/graphics stop with a visible diagnostic. */
#include <psp2/types.h>
#include <psp2/ctrl.h>
#include <psp2/kernel/processmgr.h>
#ifdef T64V_TV_TEST_M747
#include <psp2/kernel/sysmem.h>
#endif
#include <stdbool.h>
#include <stdint.h>
#ifdef T64V_STARTUP_TIMING
#include <inttypes.h>
#endif
#include <stdio.h>
#include <string.h>
#include "vita2d.h"
#include "t64v_cybergrid_m686.h"
#include "t64v_sensor_history_m1004.h"
#include "t64v_ui_font_m1006.h"
#include "t64v_rom_locator.h"
#include "t64v_board_active_normal_internal.h"
#include "../platform/t64v_cold_launch_m670.h"
#ifdef T64V_EARLY_SESSION_CACHE
#include "../platform/t64v_session_cache_m556.h"
#endif
#include "../recovered/marked_rows.h"
#include "t64v_vita_source_game_m657.h"
#ifdef T64V_RELEASE_CLEAN
#if !defined(T64V_FPS_DEFAULT_OFF) || !defined(T64V_VITA_TV_SAVES) || defined(T64V_MUSIC_PROFILE_M835) || defined(T64V_FRAME_PACING_M837) || defined(T64V_STARTUP_TIMING) || defined(T64V_TV_AUDIO_CHECK) || defined(T64V_SOURCE_FX_DIAGNOSTICS_M845) || defined(T64V_UPLOAD_MEASURE_M917) || defined(T64V_FRAME_HITCH_M848) || defined(T64V_BACKGROUND_PROFILE_M867) || defined(T64V_RENDER_TIMING_M911)
#error "Release launcher must have FPS off, TV saves and no developer instrumentation"
#endif
#endif
#if defined(T64V_READY_MUSIC) || defined(T64V_SCENE_MUSIC_TRACKS)
#define T64V_LAUNCHER_MUSIC
#endif
#if defined(T64V_TV_AUDIO_CHECK) || defined(T64V_LAUNCHER_MUSIC)
#include <psp2/kernel/threadmgr.h>
#include "t64v_vita_game_audio_m779.h"
#endif
#if defined(T64V_TV_AUDIO_CHECK) && defined(T64V_LAUNCHER_MUSIC)
#error "Select one audio output owner"
#endif
#if defined(T64V_SCENE_MUSIC_EFFECTS) && !defined(T64V_SCENE_MUSIC_TRACKS)
#error "Scene effects require scene music"
#endif
#if defined(T64V_READY_SOURCE_EFFECTS_M842) && (!defined(T64V_READY_MUSIC) || !defined(T64V_READY_SAMPLE_CACHE_M836))
#error "M842 original effects require authenticated cached READY music"
#endif
#if defined(T64V_READY_SOURCE_EFFECTS_M842) && defined(T64V_SCENE_MUSIC_EFFECTS)
#error "M842 original events cannot use synthetic ROUND/LINE/GAME OVER mapping"
#endif
#if defined(T64V_READY_EFFECTS_SILENCE_M843) && !defined(T64V_READY_SOURCE_EFFECTS_M842)
#error "M843 SILENCE effect-only player requires M842 authenticated original events"
#endif
#if defined(T64V_READY_LINE_CLEAR_EFFECTS_M844) && !defined(T64V_READY_EFFECTS_SILENCE_M843)
#error "M844 marked-line events require M843 SILENCE and M842 authenticated sound"
#endif
#if defined(T64V_SOURCE_FX_DIAGNOSTICS_M845) && !defined(T64V_READY_LINE_CLEAR_EFFECTS_M844)
#error "M845 sound diagnostics require M844 authentic line-clear source route"
#endif

#if defined(T64V_TV_AUDIO_CHECK) || defined(T64V_SCENE_MUSIC_EFFECTS)
static T64VVitaCue preferred_cue(unsigned flags)
{
    if (flags & T64V_VITA_CUE_GAME_OVER)
        return T64V_VITA_CUE_GAME_OVER;
    if (flags & T64V_VITA_CUE_ROUND)
        return T64V_VITA_CUE_ROUND;
    if (flags & T64V_VITA_CUE_LINE)
        return T64V_VITA_CUE_LINE;
    return T64V_VITA_CUE_NONE;
}
#endif
#ifdef T64V_TV_AUDIO_CHECK
#include "t64v_vita_pcm_producer.h"
#include "../platform/t64v_pcm_mixer.h"

#define AUDIO_CHECK_FLAG UINT32_C(0x80000000)
enum { AUDIO_CHECK_BLOCKS=7, AUDIO_CHECK_FRAMES=AUDIO_CHECK_BLOCKS*T64V_PCM_STREAM_BLOCK_FRAMES };
enum { LINE_CUE_FRAMES = 4 * T64V_PCM_STREAM_BLOCK_FRAMES, LINE_CUE_RAMP = 192 };
static int16_t audio_check_pcm[AUDIO_CHECK_FRAMES*2];
enum { GAME_OVER_NOTE_FRAMES = 5 * T64V_PCM_STREAM_BLOCK_FRAMES };
static int16_t line_cue_pcm[LINE_CUE_FRAMES * 2];
static int16_t game_over_pcm[GAME_OVER_NOTE_FRAMES * 4];

static int16_t check_wave(unsigned frame,unsigned period,int peak)
{
    int phase=(int)(frame%period);
    const int half=(int)period/2;
    if(phase>=half)phase=(int)period-phase;
    return (int16_t)((2*phase*peak)/half-peak);
}

static void prepare_tone(int16_t *samples, unsigned frames, unsigned period, int peak)
{
    for (unsigned i = 0; i < frames; ++i) {
        const unsigned until_end = frames - 1U - i;
        unsigned gain = i < until_end ? i : until_end;
        if (gain > LINE_CUE_RAMP)
            gain = LINE_CUE_RAMP;
        const int16_t sample = (int16_t)(check_wave(i, period, peak) * (int)gain / LINE_CUE_RAMP);
        samples[i * 2] = samples[i * 2 + 1] = sample;
    }
}

static void prepare_audio_check(void)
{
    const unsigned block_frames=T64V_PCM_STREAM_BLOCK_FRAMES;
    const unsigned unity=T64V_PCM_MIX_UNITY;
    T64VPcmMixVoice voices[2]={0};
    int16_t low[T64V_PCM_STREAM_BLOCK_FRAMES],high[T64V_PCM_STREAM_BLOCK_FRAMES];
    const int16_t *sources[]={low,high};
    for(unsigned block=0;block<AUDIO_CHECK_BLOCKS;block++){
        if(block==0)(void)t64v_pcm_mix_set_gains(&voices[0],unity,unity/2,block_frames);
        if(block==2)(void)t64v_pcm_mix_set_gains(&voices[1],unity/2,unity,block_frames);
        if(block==3)(void)t64v_pcm_mix_set_gains(&voices[0],0,0,block_frames);
        if(block==6)(void)t64v_pcm_mix_set_gains(&voices[1],0,0,block_frames);
        for(unsigned i=0;i<block_frames;i++){
            unsigned frame=block*block_frames+i;
            low[i]=check_wave(frame,96,2600);
            high[i]=check_wave(frame,60,2300);
        }
        (void)t64v_pcm_mix(voices,sources,2,audio_check_pcm+2*block*block_frames,block_frames);
    }

    prepare_tone(line_cue_pcm, LINE_CUE_FRAMES, 54, 3500);
    prepare_tone(game_over_pcm, GAME_OVER_NOTE_FRAMES, 160, 4100);
    prepare_tone(game_over_pcm + GAME_OVER_NOTE_FRAMES * 2, GAME_OVER_NOTE_FRAMES, 224, 4100);
}

typedef struct {
    T64VVitaPcmStream *stream;
    T64VVitaPcmProducer producer;
    size_t cursor, frames;
    const int16_t *samples;
    T64VVitaCue pending;
    bool active;
    bool held;
} AudioCheck;

static int render_cue(void *context, int16_t *output, size_t frames, size_t *written)
{
    AudioCheck *check = context;
    if (frames > check->frames - check->cursor)
        return -1;
    memcpy(output, check->samples + check->cursor * 2, frames * 2 * sizeof *output);
    check->cursor += frames;
    *written = frames;
    return 0;
}

static void update_audio_check(AudioCheck *check, bool pressed, T64VVitaCue automatic)
{
    const bool manual = pressed && !check->held;
    check->held = pressed;
    /* Keep one automatic cue. Later events can share that pending cue. */
    if (check->pending == T64V_VITA_CUE_NONE)
        check->pending = automatic;

    if (!check->active) {
        T64VVitaCue cue = check->pending;
        if (cue == T64V_VITA_CUE_NONE && manual)
            cue = T64V_VITA_CUE_ROUND;
        if (cue == T64V_VITA_CUE_NONE)
            return;
        const int queued = check->stream ? t64v_vita_pcm_stream_queued_frames(check->stream) : 0;
        if (queued > 0)
            return;
        check->pending = T64V_VITA_CUE_NONE;
        if (queued < 0 && t64v_vita_pcm_stream_release_failed(&check->stream) != 0)
            return;
        if (!check->stream && t64v_vita_pcm_stream_start(&check->stream) < 0)
            return;
        if (t64v_vita_pcm_producer_init(&check->producer, check->stream, T64V_PCM_OUTPUT_RATE) < 0)
            return;
        check->cursor = 0;
        switch (cue) {
        case T64V_VITA_CUE_GAME_OVER:
            check->frames = 2 * GAME_OVER_NOTE_FRAMES;
            check->samples = game_over_pcm;
            break;
        case T64V_VITA_CUE_LINE:
            check->frames = LINE_CUE_FRAMES;
            check->samples = line_cue_pcm;
            break;
        default:
            check->frames = AUDIO_CHECK_FRAMES;
            check->samples = audio_check_pcm;
            break;
        }
        check->active = true;
    }
    if (check->cursor < check->frames) {
        size_t rendered;
        int rc = t64v_vita_pcm_producer_pump(&check->producer, render_cue, check,
                                            check->frames - check->cursor, &rendered);
        if (rc) {
            check->active = rc == T64V_PCM_STREAM_FULL;
            return;
        }
    }
    check->active = t64v_vita_pcm_producer_finish(&check->producer) == T64V_PCM_STREAM_FULL;
}

static void close_audio_check(AudioCheck *check)
{
    if (!check->stream)
        return;
    if (check->active) {
        while (t64v_vita_pcm_producer_finish(&check->producer) == T64V_PCM_STREAM_FULL) {
            if (sceKernelDelayThread(1000) < 0)
                break;
        }
    }
    (void)t64v_vita_pcm_stream_finish(&check->stream, NULL);
}
#endif

#ifdef T64V_LAUNCHER_MUSIC
#include "t64v_vita_music_session.h"
#ifdef T64V_READY_SAMPLE_CACHE_M836
#ifndef T64V_READY_MUSIC
#error "Music sample cache requires READY music"
#endif
#include "t64v_music_sample.h"
#endif
#ifdef T64V_MUSIC_PROFILE_M835
#ifndef T64V_READY_MUSIC
#error "The music timing profile requires the READY music route"
#endif
#include "t64v_vita_music_profile_m835.h"
#endif
#if defined(T64V_FRAME_PACING_M837) && !defined(T64V_MUSIC_PROFILE_M835)
#error "Frame pacing M837 requires the M835 round profiling lifecycle"
#endif
#ifdef T64V_FRAME_PACING_M837
#include "../platform/t64v_frame_pacing_m837.h"
static T64VFramePacingM837 scene_frame_pacing;
#endif
#if defined(T64V_FRAME_HITCH_M848) && !defined(T64V_FRAME_PACING_M837)
#error "Frame hitch tracing M848 requires the frame pacing lifecycle"
#endif
#ifdef T64V_FRAME_HITCH_M848
static T64VFrameHitchesM848 scene_frame_hitches;
#endif

#ifdef T64V_BACKGROUND_PROFILE_M867
#ifndef T64V_FRAME_HITCH_M848
#error "Background decoder timing requires frame hitch tracing"
#endif
static uint64_t scene_decode_us;
static unsigned scene_decodes;
#ifdef T64V_HEADROOM_M904
#include "../platform/t64v_background_headroom_m904.h"
static T64VHeadroomM904 scene_headroom;
static bool scene_headroom_invalid;
#ifdef T64V_RENDER_TIMING_M911
static T64VRenderProfileM911 scene_render_profile;
static bool scene_render_invalid;
#endif
#endif
#ifdef T64V_BACKGROUND_SCHED_M899
#include "../platform/t64v_background_profile_m900.h"
static T64VBackgroundProfileM900 scene_background_profile;
static unsigned scene_cache_hits;
static bool scene_background_invalid;
#endif

/* The live decoder runs synchronously on the launcher thread. */
int __real_t64v_rom_decode_staged_game_image_m863(T64VRom *, uint32_t, uint8_t *);
int __wrap_t64v_rom_decode_staged_game_image_m863(T64VRom *rom, uint32_t handle, uint8_t *pixels)
{
    uint64_t begin = sceKernelGetProcessTimeWide();
    int rc = __real_t64v_rom_decode_staged_game_image_m863(rom, handle, pixels);
    uint64_t end = sceKernelGetProcessTimeWide();
    if (!rc) {
        scene_decodes++;
        if (end < begin || end - begin > UINT64_MAX - scene_decode_us)
            scene_decode_us = UINT64_MAX;
        else
            scene_decode_us += end - begin;
    }
    return rc;
}
#ifdef T64V_BACKGROUND_SCHED_M899
/* M867 counts exactly one private image fill per delivery. On a cache
 * miss the existing wrapped synchronous decoder already accounts for
 * its work; only count completed cache copies here. */
int __real_t64v_background_prep_decode_m898(const T64VBackgroundPrepM898 *,
    T64VRom *,uint64_t,uint64_t,uint32_t,uint8_t *);
int __wrap_t64v_background_prep_decode_m898(const T64VBackgroundPrepM898 *p,
    T64VRom *rom,uint64_t source,uint64_t session,uint32_t handle,uint8_t *pixels)
{
    uint64_t begin=sceKernelGetProcessTimeWide();
    int rc=__real_t64v_background_prep_decode_m898(p,rom,source,session,handle,pixels);
    uint64_t end=sceKernelGetProcessTimeWide();
    if(rc==1){
        scene_cache_hits++;
        scene_decodes++;
        if(end<begin || end-begin>UINT64_MAX-scene_decode_us)scene_decode_us=UINT64_MAX;
        else scene_decode_us+=end-begin;
    }
    return rc;
}
#endif
#endif

static T64VVitaMusicSession scene_music;
#ifdef T64V_READY_SOURCE_EFFECTS_M842
#include "t64v_vita_ready_effects_m842.h"
#endif
#ifdef T64V_READY_EFFECTS_SILENCE_M843
#include "t64v_vita_music_silence_m843.h"
#endif

static void reset_scene_music(void)
{
    const bool muted = scene_music.mute_music;
    memset(&scene_music, 0, sizeof scene_music);
    scene_music.mute_music = muted;
    scene_music.queue_blocks = 5;
#ifdef T64V_READY_MUSIC
    /* M834 handheld comparison: replenish enough PCM at a 38 Hz cadence. */
    scene_music.render_blocks = 3;
#endif
}

#ifdef T64V_MUSIC_PROFILE_M835
static bool scene_profile_pending;

static void save_scene_music_profile(void)
{
    if (!scene_profile_pending || scene_music.stream)
        return;
    /* The worker has been joined/released before its counters are read. */
    int rc = t64v_music_profile_save_m835(&scene_music, "ux0:data/T64V/music-m835.csv");
    if (rc < 0)
        fprintf(stderr, "Music profile: %d\n", rc);
#ifdef T64V_FRAME_PACING_M837
    if (scene_frame_pacing.frames) {
        int pace_rc = t64v_frame_pacing_save_m837(&scene_frame_pacing,
                                                 "ux0:data/T64V/frame-m837.csv");
        if (pace_rc < 0)
            fprintf(stderr, "Frame pacing profile: %d\n", pace_rc);
#ifdef T64V_FRAME_HITCH_M848
        if (t64v_frame_hitches_save_m848(&scene_frame_hitches, "ux0:data/T64V/frame-hitches-m848.csv") < 0)
            fprintf(stderr, "Frame hitch profile write failed\n");
#ifdef T64V_BACKGROUND_PROFILE_M867
        if (t64v_background_decode_save_m867(&scene_frame_hitches, "ux0:data/T64V/background-decode-m867.csv") < 0)
#else
        if (t64v_background_frames_save_m857(&scene_frame_hitches, "ux0:data/T64V/background-frames-m857.csv") < 0)
#endif
            fprintf(stderr, "Background frame profile write failed\n");
#ifdef T64V_BACKGROUND_SCHED_M899
        if(scene_background_invalid || scene_background_profile.frames!=scene_frame_pacing.frames ||
           t64v_background_profile_save_m900(&scene_background_profile,
               "ux0:data/T64V/background-prep-m900.csv")<0)
            fprintf(stderr,"Background preparation profile write failed\n");
#endif
#ifdef T64V_HEADROOM_M904
        if(scene_headroom_invalid || scene_headroom.frames!=scene_frame_pacing.frames ||
           t64v_headroom_save_m904(&scene_headroom,"ux0:data/T64V/background-headroom-m904.csv")<0)
            fprintf(stderr,"Background headroom profile write failed\n");
#ifdef T64V_RENDER_TIMING_M911
        if(scene_render_invalid||scene_headroom_invalid||scene_headroom.pending||
           scene_render_profile.frames!=scene_frame_pacing.frames||
           scene_render_profile.frames!=scene_headroom.frames||
           scene_render_profile.eligible!=scene_headroom.budget.eligible||
           scene_render_profile.sum[T64V_RENDER_PREPARE_M911]!=scene_headroom.sum[1]||
           scene_render_profile.peak[T64V_RENDER_PREPARE_M911]!=scene_headroom.peak[1]||
           t64v_render_profile_save_m911(&scene_render_profile,"ux0:data/T64V/render-timing-m911.csv")<0)
            fprintf(stderr,"Render timing profile write failed\n");
#endif
#endif
        if (t64v_music_profile_save_gaps_m849(&scene_music, &scene_frame_hitches,
                                            "ux0:data/T64V/audio-gaps-m849.csv") < 0)
            fprintf(stderr, "Audio gap profile write failed\n");
#endif
    }
#endif
    scene_profile_pending = false;
}
#endif
static T64VMusicBank scene_bank;
static uint8_t scene_control[T64V_MUSIC_BANK_CONTROL_MAX];
enum { SCENE_MUSIC_TEMPO_US = 500000 };
#ifdef T64V_READY_MUSIC
#include "../recovered/scene4_original_mode_code.h"
static const unsigned scene_tracks[] = {2, 1, 0, 9};
#else
static const unsigned scene_tracks[] = { T64V_SCENE_MUSIC_TRACKS };
_Static_assert(sizeof scene_tracks / sizeof scene_tracks[0] == 3, "menu, play and result track IDs");
#endif
_Static_assert(T64V_MUSIC_SEQUENCE_COUNT_M782 <= 32, "scene track mask");

static uint32_t check_scene_tracks(T64VRom *source)
{
    uint32_t checked = 0, disabled = 0;
    for (size_t i = 0; i < sizeof scene_tracks / sizeof scene_tracks[0]; ++i) {
        unsigned track = scene_tracks[i];
        if (track >= T64V_MUSIC_SEQUENCE_COUNT_M782) {
            fprintf(stderr, "Music track %u disabled: %d\n", track, T64V_ROM_ERR_PARAM);
            continue;
        }

        const uint32_t bit = UINT32_C(1) << track;
        if (checked & bit)
            continue;
        checked |= bit;
        int rc = t64v_music_player_check_track(source, &scene_bank, track, T64V_PCM_OUTPUT_RATE,
                                              SCENE_MUSIC_TEMPO_US);
        if (rc == T64V_ROM_ERR_IO) {
            fprintf(stderr, "Music track %u check: %d\n", track, rc);
        } else if (rc) {
            disabled |= bit;
            fprintf(stderr, "Music track %u disabled: %d\n", track, rc);
        }
    }
#ifdef T64V_MULTI_AUDIO_M961
    /* Separate optional preflight: a failed track12 check must not
     * alter solo track selection or disable verified cached SFX. */
    if(t64v_music_player_check_track(source,&scene_bank,12,T64V_PCM_OUTPUT_RATE,
                                    SCENE_MUSIC_TEMPO_US))
        disabled|=UINT32_C(1)<<12;
#endif
    return disabled;
}

#ifdef T64V_SCENE_MUSIC_EFFECTS
static T64VMusicBank scene_effects_bank;
static uint8_t scene_effects_control[T64V_MUSIC_BANK_CONTROL_MAX];
static const unsigned scene_effects[] = { T64V_SCENE_MUSIC_EFFECTS };
static const T64VVitaCue scene_cues[] = {
    T64V_VITA_CUE_ROUND, T64V_VITA_CUE_LINE, T64V_VITA_CUE_GAME_OVER,
};
_Static_assert(sizeof scene_effects / sizeof scene_effects[0] == sizeof scene_cues / sizeof scene_cues[0],
               "round, line and game over effect IDs");

static unsigned load_scene_effects(T64VRom *source)
{
    int status = t64v_rom_music_bank_read(source, T64V_MUSIC_BANK_EFFECTS,
                                          scene_effects_control, sizeof scene_effects_control,
                                          &scene_effects_bank);
    if (status) {
        fprintf(stderr, "Effects bank: %d\n", status);
        return 0;
    }
    unsigned enabled = 0;
    for (size_t i = 0; i < sizeof scene_cues / sizeof scene_cues[0]; ++i) {
        unsigned effect = scene_effects[i];
        status = t64v_music_player_check_effect(source, &scene_effects_bank, effect, T64V_PCM_OUTPUT_RATE);
        if (status == 1)
            enabled |= scene_cues[i];
        else
            fprintf(stderr, "Scene effect %u disabled: %d\n", effect, status);
    }
    return enabled;
}

static int play_scene_effect(T64VVitaCue cue)
{
    for (size_t i = 0; i < sizeof scene_cues / sizeof scene_cues[0]; ++i) {
        if (scene_cues[i] != cue)
            continue;
        unsigned effect = scene_effects[i];
        int rc = t64v_vita_music_session_play_effect(&scene_music, &scene_effects_bank, effect, 100, 64, 80);
        if (rc < 0)
            fprintf(stderr, "Scene effect %u: %d\n", effect, rc);
        return rc;
    }
    return 0;
}
#endif

static unsigned scene_track(const T64VColdSessionM613 *session, unsigned previous)
{
#ifdef T64V_READY_MUSIC
    (void)previous;
    const uint8_t *scene = session->frame.setup.scene;
    /* The first committed active dispatch follows READY confirmation.
     * Pause retains this dispatch and the original music cursor. */
    if (session->state != T64V_COLD_LIVE_M613 || session->frame.worker.stop_pc != 0x800151b0U ||
        t64v_read_be16(scene + 4) != 1)
        return T64V_MUSIC_SEQUENCE_COUNT_M782;
    const int code = t64v_original_scene4_mode_code((uint16_t)t64v_read_be16(scene + 64),
                                                 t64v_read_be16(scene + 38), t64v_read_be16(scene + 20));
#ifdef T64V_READY_EFFECTS_SILENCE_M843
    /* The original source routes READY selector 4/5 to no music
     * sequence. Only the five established player-choice dispatches
     * can use the effects-only audio clock. Other unsupported source
     * mode codes must NOT silently create an output owner. */
    const unsigned source_mode=(uint16_t)t64v_read_be16(scene + 64);
    const int16_t choice=t64v_read_be16(scene + 38);
    if (code < 0 && (choice==4 || choice==5) &&
        (source_mode==0 || source_mode==1 || source_mode==2 ||
         source_mode==4 || source_mode==8))
        return T64V_MUSIC_EFFECTS_ONLY_TRACK_M843;
#endif
    return code < 0 ? T64V_MUSIC_SEQUENCE_COUNT_M782 : (unsigned)code;
#else
    if (session->state != T64V_COLD_LIVE_M613)
        return scene_tracks[0];
    switch (t64v_vita_audio_phase(session)) {
    case T64V_VITA_AUDIO_READY:
    case T64V_VITA_AUDIO_PLAYING:
        return scene_tracks[1];
    case T64V_VITA_AUDIO_GAME_OVER:
        return scene_tracks[2];
    default:
        return previous;
    }
#endif
}

typedef enum {
    SCENE_MUSIC_REQUEST_DONE,
    SCENE_MUSIC_REQUEST_NEW,
    SCENE_MUSIC_REQUEST_RETRY,
} SceneMusicAttempt;

typedef struct {
    unsigned track;
    SceneMusicAttempt attempt;
    int output_error;
    uint32_t disabled_tracks;
#ifdef T64V_SCENE_MUSIC_EFFECTS
    unsigned enabled_cues;
    T64VVitaCue pending_cue;
#endif
#ifdef T64V_RESULT_EFFECTS_M957
    uint32_t result_bit_m957;
    unsigned result_phase_m957,result_record_m957,result_level_m957,result_steps_m957;
#endif
#ifdef T64V_MENU_EFFECTS_M959
    uint8_t menu_counters_m959[T64V_EFFECT_EVENT_CHANNELS_M839];
    T64VEffectRequestM842 menu_queue_m959[16];
    uint8_t menu_age_m959[16];
    unsigned menu_pending_m959,menu_idle_m959,menu_ready_steps_m992;
    unsigned menu_join_phase_m999;
    bool menu_owned_m959,menu_closing_m959;
#endif
#ifdef T64V_MULTI_AUDIO_M961
    unsigned multi_phase_m961,multi_roster_m961,multi_choice_m961,multi_scene_m998;
    unsigned multi_wait_m961,multi_pending_age_m961;
#ifdef T64V_SURVIVOR_AUDIO_M962
    uint32_t multi_dead_m962;
#endif
#endif
} SceneMusicRequest;

#ifdef T64V_RESULT_EFFECTS_M957
#define service_scene_music service_ready_music_m957
#endif
static void service_scene_music(T64VRom *source, const T64VColdSessionM613 *session,
                                 const T64VVitaColdReportM614 *report, SceneMusicRequest *request)
{
    unsigned track = scene_track(session, request->track);
#ifdef T64V_MUSIC_PROFILE_M835
    if (track == T64V_MUSIC_SEQUENCE_COUNT_M782 || t64v_read_be16(session->frame.setup.scene + 70))
        t64v_music_profile_active_m835(false);
#endif
#ifdef T64V_READY_MUSIC
    if (track == T64V_MUSIC_SEQUENCE_COUNT_M782) {
        request->track = track;
        request->attempt = SCENE_MUSIC_REQUEST_DONE;
#ifdef T64V_READY_SOURCE_EFFECTS_M842
        source_fx_cancel_m842();
#endif
    }
    /* Drain a departing round before reusing its player. This also
     * restarts the opening if the next round selects the same track. */
    if (request->track == T64V_MUSIC_SEQUENCE_COUNT_M782 && scene_music.selection.player.rom) {
#ifdef T64V_MUSIC_PROFILE_M835
        t64v_music_profile_active_m835(false);
#endif
        if (scene_music.stream && t64v_vita_pcm_stream_queued_frames(scene_music.stream) >=
                                      T64V_PCM_STREAM_BLOCK_FRAMES)
            return;
        int rc = t64v_vita_music_session_finish(&scene_music);
        if (rc < 0 && rc != request->output_error)
            fprintf(stderr, "Music close: %d\n", rc);
        request->output_error = rc < 0 ? rc : 0;
        if (scene_music.stream)
            return;
#ifdef T64V_MUSIC_PROFILE_M835
        save_scene_music_profile();
#endif
        reset_scene_music();
    }
    if (track == T64V_MUSIC_SEQUENCE_COUNT_M782 || t64v_read_be16(session->frame.setup.scene + 70)) {
#ifdef T64V_READY_SOURCE_EFFECTS_M842
        /* Preserve cyclic counters across a true pause/resume, but
         * never replay a queued effect from before pause. */
        if (scene_source_fx_ready_m842 && scene_source_fx_m842.armed &&
            scene_source_fx_m842.count)
            (void)t64v_effect_bridge_suspend_m842(&scene_source_fx_m842);
#endif
        return;
    }
#endif
    if (track != request->track) {
        request->track = track;
        bool enabled = track < T64V_MUSIC_SEQUENCE_COUNT_M782 &&
                       !(request->disabled_tracks & (UINT32_C(1) << track));
#ifdef T64V_READY_EFFECTS_SILENCE_M843
        if (track == T64V_MUSIC_EFFECTS_ONLY_TRACK_M843 && scene_source_fx_ready_m842)
            enabled = true;
#endif
        request->attempt = enabled ? SCENE_MUSIC_REQUEST_NEW : SCENE_MUSIC_REQUEST_DONE;
    }
    if (request->attempt != SCENE_MUSIC_REQUEST_DONE) {
#ifdef T64V_MUSIC_PROFILE_M835
        const bool first_selection = !scene_music.selection.player.rom
#ifdef T64V_READY_EFFECTS_SILENCE_M843
            || scene_music.track == T64V_MUSIC_EFFECTS_ONLY_TRACK_M843
#endif
            ;
#endif
#ifdef T64V_READY_EFFECTS_SILENCE_M843
        int rc = track == T64V_MUSIC_EFFECTS_ONLY_TRACK_M843 ?
            t64v_vita_music_session_effects_only_m843(&scene_music, source,
                                                       &scene_bank, SCENE_MUSIC_TEMPO_US) :
            t64v_vita_music_session_select(&scene_music, source, &scene_bank, track,
                                           SCENE_MUSIC_TEMPO_US);
#else
        int rc = t64v_vita_music_session_select(&scene_music, source, &scene_bank, track,
                                               SCENE_MUSIC_TEMPO_US);
#endif
#ifdef T64V_MUSIC_PROFILE_M835
        if (!rc && first_selection
#ifdef T64V_READY_EFFECTS_SILENCE_M843
            && track < T64V_MUSIC_SEQUENCE_COUNT_M782
#endif
        ) {
            t64v_music_profile_reset_m835(track);
#ifdef T64V_FRAME_PACING_M837
            t64v_frame_pacing_reset_m837(&scene_frame_pacing, track);
#endif
#ifdef T64V_FRAME_HITCH_M848
            t64v_frame_hitches_reset_m848(&scene_frame_hitches, track);
#ifdef T64V_HEADROOM_M904
            t64v_headroom_reset_m904(&scene_headroom,track);
            scene_headroom_invalid=false;
#ifdef T64V_RENDER_TIMING_M911
            t64v_render_profile_reset_m911(&scene_render_profile,track);
            scene_render_invalid=false;
#endif
#endif
#ifdef T64V_BACKGROUND_SCHED_M899
            t64v_background_profile_reset_m900(&scene_background_profile,track);
            scene_background_invalid=false;
#endif
#endif
            scene_profile_pending = true;
        }
#endif
        /* A busy mix has not tried reading the new track yet. Keep its
         * request and any remaining I/O retry while service finishes it. */
        if (rc != T64V_PCM_STREAM_FULL)
            request->attempt = rc == T64V_ROM_ERR_IO && request->attempt == SCENE_MUSIC_REQUEST_NEW
                ? SCENE_MUSIC_REQUEST_RETRY : SCENE_MUSIC_REQUEST_DONE;
        if (rc < 0)
            fprintf(stderr, "Music track %u: %d\n", track, rc);
    }
#ifdef T64V_READY_SOURCE_EFFECTS_M842
    if (scene_source_fx_ready_m842 &&
        scene_music.selection.player.rom == source &&
        request->attempt == SCENE_MUSIC_REQUEST_DONE) {
        if (!scene_source_fx_m842.armed) {
            (void)t64v_effect_bridge_round_m842(&scene_source_fx_m842, 1);
#ifdef T64V_SOURCE_FX_DIAGNOSTICS_M845
            /* Count only original events actually observed and effect
             * records accepted by the READY worker in THIS round. */
            t64v_source_fx_diag_begin_m845(&scene_source_fx_diag_m845,
                                           scene_music.track);
#endif
        }
        source_fx_service_m842(report);
    }
#endif
#ifdef T64V_SCENE_MUSIC_EFFECTS
    if (request->enabled_cues) {
        const unsigned reported = report->completed ? report->audio_cues : 0;
        const unsigned allowed = request->enabled_cues & t64v_vita_audio_allowed(session);
        const T64VVitaCue cue = preferred_cue((reported | request->pending_cue) & allowed);
        request->pending_cue = T64V_VITA_CUE_NONE;
        /* A fresh cue can wait until the next frame. Give the usual
         * priority to eligible cues from either frame. */
        if (cue && play_scene_effect(cue) == T64V_VITA_MUSIC_EFFECT_DEFERRED && (reported & cue))
            request->pending_cue = cue;
    }
#else
    (void)report;
#endif
#ifdef T64V_READY_EFFECTS_SILENCE_M843
    /* In an original SILENCE game, selected audio contains no music.
     * Do not start an idle output port, fill silent buffers or spend
     * per-frame PCM CPU until the first original effect was admitted.
     * Once any effect has started, maintain the one audio clock so
     * its tail can decay without a second worker or arbitrary cuts. */
    if (track == T64V_MUSIC_EFFECTS_ONLY_TRACK_M843 &&
        !scene_music.stream && !scene_music.selection.player.next_order)
        return;
#endif
#ifdef T64V_MUSIC_PROFILE_M835
    if (scene_profile_pending) {
        t64v_music_profile_active_m835(true);
        t64v_music_profile_begin_m835(source, &scene_music);
    }
#endif
    int rc = t64v_vita_music_session_service(&scene_music);
#ifdef T64V_MUSIC_PROFILE_M835
    if (scene_profile_pending)
        t64v_music_profile_end_m835(source, &scene_music, rc);
#endif
    if (rc < 0 && rc != request->output_error)
        fprintf(stderr, "Music output: %d\n", rc);
    request->output_error = rc < 0 ? rc : 0;
}

#ifdef T64V_RESULT_EFFECTS_M957
#undef service_scene_music
#ifdef T64V_MENU_EFFECTS_M959
#define service_scene_music service_result_music_m959
#endif
#include "t64v_vita_result_effects_m957.h"
#ifdef T64V_MENU_EFFECTS_M959
#undef service_scene_music
#ifdef T64V_MULTI_AUDIO_M961
#define service_scene_music service_menu_music_m961
#endif
#include "t64v_vita_menu_effects_m959.h"
#ifdef T64V_MULTI_AUDIO_M961
#undef service_scene_music
#include "t64v_vita_multi_audio_m961.h"
#endif
#endif
#endif
static void finish_scene_music(void)
{
#ifdef T64V_MUSIC_PROFILE_M835
    t64v_music_profile_active_m835(false);
#endif
    int rc;
    while ((rc = t64v_vita_music_session_finish(&scene_music)) == T64V_PCM_STREAM_FULL) {
        if (sceKernelDelayThread(1000) < 0)
            break;
    }
    if (rc < 0 && scene_music.stream)
        (void)t64v_vita_music_session_finish(&scene_music);
#ifdef T64V_MUSIC_PROFILE_M835
    save_scene_music_profile();
#endif
}
#endif

__attribute__((used)) const SceSize sceUserMainThreadStackSize=0x40000U;
#define DATA_DIR "ux0:data/T64V"
#define GOLD 0xff77c8efU
#define WHITE 0xffffffffU
#ifdef T64V_STARTUP_TIMING
typedef struct {
    uint64_t begin, rom_begin, rom_end, loading_done, owner_ready, graphics_ready, loop_begin, first_frame;
    T64VRomVerifyTiming rom;
    int presented;
#ifdef T64V_EARLY_SESSION_CACHE
    int session_cache_ready;
#endif
} StartupTiming;

static int append_startup_timing(const StartupTiming *timing)
{
    if (!timing->rom.valid || timing->rom_begin < timing->begin || timing->rom_end < timing->rom_begin ||
        timing->loading_done < timing->rom_end || timing->owner_ready < timing->loading_done ||
        timing->graphics_ready < timing->owner_ready || timing->loop_begin < timing->graphics_ready ||
        timing->first_frame < timing->loop_begin)
        return -1;

    const uint64_t rom_us = timing->rom_end - timing->rom_begin;
    if (timing->rom.read_us > rom_us || timing->rom.normalize_us > rom_us - timing->rom.read_us ||
        timing->rom.hash_us > rom_us - timing->rom.read_us - timing->rom.normalize_us)
        return -1;

    FILE *report = fopen(DATA_DIR "/startup-timing.csv", "a");
    if (!report)
        return -1;
    int written = fprintf(report,
#ifdef T64V_EARLY_SESSION_CACHE
                          "\nstartup-v4,"
#elif defined(T64V_ROM_VERIFY_LARGE_READ)
                          "\nstartup-v3,"
#else
                          "\nstartup-v2,"
#endif
                          "%" PRIu64 ",%" PRIu64 ",%" PRIu64
                          ",%" PRIu64 ",%" PRIu64 ",%" PRIu64
                          ",%" PRIu64 ",%" PRIu64 ",%" PRIu64
                          ",%" PRIu64 ",%" PRIu64 ",%" PRIu64
#ifdef T64V_ROM_VERIFY_LARGE_READ
                          ",%" PRIu32
#endif
#ifdef T64V_EARLY_SESSION_CACHE
                          ",%d"
#endif
                          "\n",
                          timing->rom_begin - timing->begin, rom_us,
                          timing->graphics_ready - timing->rom_end,
                          timing->loop_begin - timing->graphics_ready,
                          timing->first_frame - timing->loop_begin,
                          timing->first_frame - timing->begin,
                          timing->rom.read_us, timing->rom.normalize_us, timing->rom.hash_us,
                          timing->loading_done - timing->rom_end,
                          timing->owner_ready - timing->loading_done,
                          timing->graphics_ready - timing->owner_ready
#ifdef T64V_ROM_VERIFY_LARGE_READ
                          , timing->rom.read_bytes
#endif
#ifdef T64V_EARLY_SESSION_CACHE
                          , timing->session_cache_ready
#endif
    );
    int closed = fclose(report);
    return written < 0 || closed != 0 ? -1 : 0;
}
#endif
static vita2d_texture *grid_atlas;
static vita2d_texture *ui_font_m1006,*ui_background_m1006;
static T64VRom rom;
static T64VColdGraphicsM623 owner;
static T64VVitaColdLoopM614 loop;
static T64VVitaSourceGameM657 game;
static char path[512];
static char error_detail[7][64];
#ifdef T64V_TV_TEST_M747
/* Compile-time opt-in for the private side-by-side test package only.
 * Hardware detection is independent of topology (all pads can detach).
 * Diagnostics use non-consuming peeks; do not pass these to the game. */
static int tv_test;
#endif
#ifdef T64V_TEST_LAUNCHER_M671
const char *t64v_test_error_row_m713(unsigned row){return row<7?error_detail[row]:NULL;}
#endif

/* T64V-authored diagnostic font, not the original ROM font. */
static const uint8_t font[40][7]={
{0,0,0,0,0,0,0},
{14,17,17,31,17,17,17},{30,17,17,30,17,17,30},{14,17,16,16,16,17,14},
{30,17,17,17,17,17,30},{31,16,16,30,16,16,31},{31,16,16,30,16,16,16},
{14,17,16,23,17,17,14},{17,17,17,31,17,17,17},{31,4,4,4,4,4,31},
{7,2,2,2,18,18,12},{17,18,20,24,20,18,17},{16,16,16,16,16,16,31},
{17,27,21,21,17,17,17},{17,25,21,19,17,17,17},{14,17,17,17,17,17,14},
{30,17,17,30,16,16,16},{14,17,17,17,21,18,13},{30,17,17,30,20,18,17},
{15,16,16,14,1,1,30},{31,4,4,4,4,4,4},{17,17,17,17,17,17,14},
{17,17,17,17,17,10,4},{17,17,17,21,21,21,10},{17,17,10,4,10,17,17},
{17,17,10,4,4,4,4},{31,1,2,4,8,16,31},
{14,17,19,21,25,17,14},{4,12,4,4,4,4,14},{14,17,1,6,8,16,31},
{30,1,1,14,1,1,30},{2,6,10,18,31,2,2},{31,16,30,1,1,17,14},
{14,16,16,30,17,17,14},{31,1,2,4,8,8,8},{14,17,17,14,17,17,14},{14,17,17,15,1,1,14},
{0,0,0,0,0,6,6},{0,0,6,0,6,0,0},{1,1,2,4,8,16,16}};
#ifdef T64V_TEST_LAUNCHER_M671
void t64v_test_observe_text_m1003(const char *);
#endif
static void text(int x,int y,const char *s,int scale,uint32_t color)
{
#ifdef T64V_TEST_LAUNCHER_M671
    t64v_test_observe_text_m1003(s);
#endif
    while(*s){
        unsigned char c=(unsigned char)*s++;unsigned index=c>='A'&&c<='Z'?c-'A'+1U:c>='0'&&c<='9'?c-'0'+27U:c=='.'?37U:0;
        if(c==':')index=38U;
        if(c=='/')index=39U;
        /* Merge horizontal ink runs to reduce debug draw calls. */
        for(int row=0;row<7;row++){
            unsigned bits=font[index][row];
            for(int col=0;col<5;){
                if(!(bits&(16U>>col))){col++;continue;}
                int start=col;while(col<5&&(bits&(16U>>col)))col++;
                vita2d_draw_rectangle((float)(x+start*scale),(float)(y+row*scale),(float)((col-start)*scale),(float)scale,color);
            }
        }
        x+=6*scale;
    }
}
/* The game already loaded the authenticated original font and Context B
 * backgrounds during startup. Upload only after a menu is first opened. */
static void ui_prepare_m1006(void)
{
    if(!loop.menu.ready||!loop.menu.text.ready||!loop.menu.atlas.ready||
       !loop.menu.style.ready||owner.hook_mask!=15U)return;
    if(!ui_font_m1006){
        vita2d_texture *t=vita2d_create_empty_texture(640,16);
        if(t){
            unsigned stride=vita2d_texture_get_stride(t);
            uint8_t *pixels=vita2d_texture_get_datap(t);
            if(vita2d_texture_get_width(t)==640U&&vita2d_texture_get_height(t)==16U&&
               vita2d_texture_get_format(t)==SCE_GXM_TEXTURE_FORMAT_A8B8G8R8&&
               pixels&&stride<=UINT32_MAX/16U&&
               !t64v_ui_font_pack_m1006(loop.menu.atlas.rgba8888,
                   sizeof(loop.menu.atlas.rgba8888),pixels,stride,(size_t)stride*16U)){
                vita2d_texture_set_filters(t,SCE_GXM_TEXTURE_FILTER_POINT,SCE_GXM_TEXTURE_FILTER_POINT);
                ui_font_m1006=t;
            }else vita2d_free_texture(t);
        }
    }
    if(ui_font_m1006&&!ui_background_m1006){
        vita2d_texture *t=vita2d_create_empty_texture(320,240);
        if(t){
            unsigned stride=vita2d_texture_get_stride(t);
            uint8_t *pixels=vita2d_texture_get_datap(t);
            if(vita2d_texture_get_width(t)==320U&&vita2d_texture_get_height(t)==240U&&
               vita2d_texture_get_format(t)==SCE_GXM_TEXTURE_FORMAT_A8B8G8R8&&
               pixels&&stride<=UINT32_MAX/240U&&
               !t64v_sensor_history_decode_m1004(owner.b_data.source[2],
                   sizeof(owner.b_data.source[2]),pixels,stride,(size_t)stride*240U)){
                vita2d_texture_set_filters(t,SCE_GXM_TEXTURE_FILTER_POINT,SCE_GXM_TEXTURE_FILTER_POINT);
                ui_background_m1006=t;
            }else vita2d_free_texture(t);
        }
    }
}

/* Source palette uses RRGGBBAA; vita2d uses AABBGGRR. */
static uint32_t ui_color_m1006(uint32_t rgba)
{
    return ((rgba&255U)<<24)|((rgba&0xff00U)<<8)|
        ((rgba>>8)&0xff00U)|((rgba>>24)&255U);
}

/* Display the same proportional 16x16 tiles and row 3..15 as the other
 * original game menus. Fallback keeps the earlier authored diagnostic font. */
static void ui_text_m1006(float x,float y,const char *s,float scale,uint32_t color)
{
    if(!ui_font_m1006){
        int fallback=(int)(scale*1.333333f+0.5f);
        text((int)x,(int)y,s,fallback>0?fallback:1,color);
        return;
    }
#ifdef T64V_TEST_LAUNCHER_M671
    t64v_test_observe_text_m1003(s);
#endif
    while(*s){
        unsigned c=(unsigned char)*s++;
        unsigned glyph=c<128U?loop.menu.text.selectors[c]:0U;
        if(glyph>=40U)glyph=0;
        unsigned width=loop.menu.text.widths[glyph];
        if(width>16U)width=8U;
        if(glyph&&width)
            vita2d_draw_texture_tint_part_scale(ui_font_m1006,x,y,
                (float)((glyph-1U)*16U),3.0f,(float)width,13.0f,scale,scale,color);
        x+=(float)(width+1U)*scale;
    }
}
static void ui_source_text_m1006(int x,int y,const char *s,uint32_t color)
{
    ui_text_m1006(120.0f+(float)x*2.25f,2.0f+(float)(y+3)*2.25f,s,2.25f,color);
}

enum { FACE_BUTTON_RADIUS=11, FACE_BUTTON_STEP=30 };

static void draw_face_button(int center_x,int center_y,uint32_t button)
{
    const float x=(float)center_x,y=(float)center_y;
    const uint32_t black=0xff000000U;
    vita2d_draw_fill_circle(x,y,FACE_BUTTON_RADIUS,black);
    switch(button){
    case SCE_CTRL_CIRCLE:
        vita2d_draw_fill_circle(x,y,6,GOLD);
        vita2d_draw_fill_circle(x,y,4,black);
        break;
    case SCE_CTRL_SQUARE:
        vita2d_draw_rectangle(x-6,y-6,12,12,GOLD);
        vita2d_draw_rectangle(x-4,y-4,8,8,black);
        break;
    case SCE_CTRL_CROSS:
        for(int stroke=0;stroke<2;stroke++){
            vita2d_draw_line(x-6+stroke,y-6,x+6+stroke,y+6,GOLD);
            vita2d_draw_line(x+6+stroke,y-6,x-6+stroke,y+6,GOLD);
        }
        break;
    case SCE_CTRL_TRIANGLE:
        for(int stroke=0;stroke<2;stroke++){
            vita2d_draw_line(x+stroke,y-6,x-6+stroke,y+5,GOLD);
            vita2d_draw_line(x+stroke,y-6,x+6+stroke,y+5,GOLD);
        }
        vita2d_draw_rectangle(x-6,y+4,13,2,GOLD);
        break;
    }
}

static int draw_face_buttons(int x,int y,uint32_t buttons)
{
    const uint32_t order[]={SCE_CTRL_TRIANGLE,SCE_CTRL_CIRCLE,SCE_CTRL_CROSS,SCE_CTRL_SQUARE};
    for(unsigned i=0;i<sizeof order/sizeof *order;i++){
        if(buttons&order[i]){
            draw_face_button(x+FACE_BUTTON_RADIUS,y+10,order[i]);
            x+=FACE_BUTTON_STEP;
        }
    }
    return x;
}

static void face_button_hint(int x,int y,uint32_t buttons,const char *action,uint32_t color)
{
    text(draw_face_buttons(x,y,buttons),y,action,3,color);
}

static vita2d_texture *create_grid(int panel_width,int bevel)
{
    const unsigned width=2U*(unsigned)panel_width;
    vita2d_texture *grid=vita2d_create_empty_texture(width,T64V_GRID_H);
    if(!grid)return NULL;
    unsigned stride=vita2d_texture_get_stride(grid);
    void *pixels=vita2d_texture_get_datap(grid);
    if(!pixels||stride<width*4U||stride%4U||stride>UINT32_MAX/T64V_GRID_H||
       vita2d_texture_get_width(grid)!=width||vita2d_texture_get_height(grid)!=T64V_GRID_H||
       vita2d_texture_get_format(grid)!=SCE_GXM_TEXTURE_FORMAT_A8B8G8R8){
        vita2d_free_texture(grid);
        return NULL;
    }
    t64v_grid_build_m686(pixels,stride/4,panel_width,bevel);
    vita2d_texture_set_filters(grid,SCE_GXM_TEXTURE_FILTER_POINT,SCE_GXM_TEXTURE_FILTER_POINT);
    return grid;
}
static void loading_line(int y,const char *message,uint32_t color)
{
    const int scale=3;
    text((960-(int)strlen(message)*6*scale)/2,y,message,scale,color);
}
enum { ROM_PROGRESS_STEPS = 4 };
typedef struct {
    vita2d_texture *grid;
    unsigned step;
} RomLoadingProgress;

static void start_launcher_frame(void)
{
#ifdef T64V_TV_TEST_M747
    if(tv_test)vita2d_wait_rendering_done();
#endif
    vita2d_start_drawing();
    vita2d_clear_screen();
}

static void start_frame_with_background(vita2d_texture *grid)
{
    start_launcher_frame();
    if(grid)vita2d_draw_texture_part(grid,0,0,0,0,960,544);
}

static void loading_screen(vita2d_texture *grid,unsigned step)
{
    const int rom_verified=step==ROM_PROGRESS_STEPS;
    const unsigned fill_width=400U*step/ROM_PROGRESS_STEPS;
    start_frame_with_background(grid);
    vita2d_draw_rectangle(110,76,740,3,GOLD);
    loading_line(101,"T64V LOADING",GOLD);
    loading_line(250,rom_verified?"ROM VERIFIED":"VERIFYING ROM",GOLD);
    vita2d_draw_rectangle(278,296,404,16,GOLD);
    vita2d_draw_rectangle(280,298,400,12,0xff000000U);
    if(fill_width)vita2d_draw_rectangle(280,298,(float)fill_width,12,GOLD);
    loading_line(350,rom_verified?"LOADING GRAPHICS":"FIRST SETUP MAY TAKE LONGER",WHITE);
    vita2d_end_drawing();
    vita2d_swap_buffers();
}
static void rom_verify_progress(void *context,uint32_t bytes_hashed)
{
    RomLoadingProgress *loading=context;
    unsigned step=bytes_hashed/(T64V_ROM_SIZE/ROM_PROGRESS_STEPS);
    /* Limit redraws at VBlank and only fill the bar after verified open. */
    if(step==loading->step||step>=ROM_PROGRESS_STEPS)return;
    loading->step=step;
    loading_screen(loading->grid,step);
}
static uint32_t buttons(uint32_t actions,uint32_t *held_actions)
{
    if(held_actions)*held_actions=0;
#ifdef T64V_TV_TEST_M747
    if(tv_test){
        SceCtrlPortInfo info={0};
        if(sceCtrlGetControllerPortInfo(&info))return 0;
        uint32_t result=0;
        const uint32_t shoulders=SCE_CTRL_LTRIGGER|SCE_CTRL_RTRIGGER;
        const uint32_t bumpers=SCE_CTRL_L1|SCE_CTRL_R1;
        for(unsigned port=1;port<=4;port++){
            if(info.port[port]!=SCE_CTRL_TYPE_DS3&&info.port[port]!=SCE_CTRL_TYPE_DS4)continue;
            SceCtrlData pad={0};
            if(sceCtrlPeekBufferPositive2((int)port,&pad,1)!=1)continue;
            uint32_t b=pad.buttons;
            if(held_actions)*held_actions|=b&actions;
            /* Report standalone actions separately from held keys. */
            if(b&&!(b&(b-1U)))result|=b&actions;
            /* A whole chord must originate on ONE physical controller.
             * Accept either pair of DS3/DS4 shoulder buttons. Canonical
             * bits below preserve the existing local chord handling. */
#ifdef T64V_TV_AUDIO_CHECK
            const uint32_t audio_keys=SCE_CTRL_SELECT|SCE_CTRL_TRIANGLE;
            if((b&(audio_keys|shoulders|bumpers))==audio_keys)result|=AUDIO_CHECK_FLAG;
#endif
            if((b&shoulders)!=shoulders&&(b&bumpers)!=bumpers)continue;
            if(b&SCE_CTRL_SELECT)result|=shoulders|SCE_CTRL_SELECT;
#ifndef T64V_RELEASE_CLEAN
            if(b&SCE_CTRL_TRIANGLE)result|=shoulders|SCE_CTRL_TRIANGLE;
#endif
        }
        return result;
    }
#endif
    SceCtrlData p={0};
    uint32_t b=sceCtrlPeekBufferPositive(0,&p,1)==1?p.buttons:0;
    if(held_actions)*held_actions=b&actions;
    return b;
}
static int exit_chord(uint32_t b)
{
    const uint32_t mask=SCE_CTRL_LTRIGGER|SCE_CTRL_RTRIGGER|SCE_CTRL_SELECT;
    return (b&mask)==mask;
}
static int exit_requested(void){return exit_chord(buttons(0,NULL));}

static void draw_grid_pillars(void)
{
    if(grid_atlas){
        vita2d_draw_texture_part(grid_atlas,0,0,0,0,120,544);
        vita2d_draw_texture_part(grid_atlas,840,0,120,0,120,544);
    }
}

static void ui_draw_background_m1006(void)
{
    draw_grid_pillars();
    if(ui_background_m1006)
        vita2d_draw_texture_scale(ui_background_m1006,120.0f,2.0f,2.25f,2.25f);
}

typedef enum {
    MENU_HELP_NONE, MENU_HELP_CONTROLS, MENU_HELP_BIO,
    MENU_HELP_SETUP_CONTROLS, MENU_HELP_PAUSED_CONTROLS
} MenuHelpPage;

static MenuHelpPage menu_help_page(const T64VColdSessionM613 *session)
{
    if(session->service.queued_resource||session->service.render.transition.gate.busy)
        return MENU_HELP_NONE;
    const uint8_t *scene;
    if(session->state==T64V_COLD_MENU_M613||session->state==T64V_COLD_RETURNED_TITLE_M712)
        scene=session->boot.worker.scene;
    else if(session->state==T64V_COLD_LIVE_M613){
        scene=session->frame.setup.scene;
        if(session->frame.worker.stop_pc==0x800151b0U&&t64v_read_be16(scene+70)>0&&
           (t64v_board_pause_scene(scene)||t64v_board_multi_pause_scene(scene)))
            return MENU_HELP_PAUSED_CONTROLS;
    }else
        return MENU_HELP_NONE;

    /* Offer help once the active, queued and requested phases agree. */
    int phase=t64v_read_be16(scene+20);
    if(t64v_read_be16(scene+22)!=phase||t64v_read_be16(scene+24)!=phase)
        return MENU_HELP_NONE;
    bool setup=phase==6||phase==8||phase==10;
    if(session->state==T64V_COLD_LIVE_M613&&
       session->frame.worker.stop_pc!=(setup?0x8001fd18U:0x8001fa70U))
        return MENU_HELP_NONE;
    if(setup)
        return t64v_read_be16(scene+42)==t64v_read_be16(scene+44)?MENU_HELP_SETUP_CONTROLS:MENU_HELP_NONE;
    if(phase!=3&&phase!=4)return MENU_HELP_NONE;
    return phase==4&&t64v_read_be16(scene+40)==2?MENU_HELP_BIO:MENU_HELP_CONTROLS;
}

static int action_pressed(uint32_t current,uint32_t previous,uint32_t action)
{
    return current==action&&!(previous&action);
}

enum {
    CONTROLS_KEYS_X=156, CONTROLS_ACTION_X=520, CONTROLS_ROW_SCALE=2,
    /* Align the six-pixel half-width symbol, leaving the black circle outside it. */
    CONTROLS_FACE_X=CONTROLS_KEYS_X-(FACE_BUTTON_RADIUS-6)
};

static void controls_action(int y,const char *action)
{
    text(CONTROLS_ACTION_X,y+4,action,CONTROLS_ROW_SCALE,WHITE);
}

static void controls_row(int y,const char *buttons_label,const char *action)
{
    text(CONTROLS_KEYS_X,y+4,buttons_label,CONTROLS_ROW_SCALE,WHITE);
    controls_action(y,action);
}

static void controls_face_row(int y,uint32_t buttons,const char *action)
{
    draw_face_buttons(CONTROLS_FACE_X,y,buttons);
    controls_action(y,action);
}

static void draw_controls(void)
{
    const char *pause_key="START",*exit_keys="L R SELECT";
#ifdef T64V_TV_TEST_M747
    if(tv_test){
        pause_key="START / OPTIONS";
        exit_keys="L1 R1 SELECT / SHARE";
    }
#endif
    text(156,126,"MENUS",3,GOLD);
    controls_row(154,"D PAD","NAVIGATE");
    controls_face_row(179,SCE_CTRL_CIRCLE,"CONFIRM");
    controls_face_row(204,SCE_CTRL_CROSS|SCE_CTRL_SQUARE,"BACK");
    text(156,236,"PLAY",3,GOLD);
    controls_row(264,"D PAD LEFT / RIGHT","MOVE");
    controls_row(289,"D PAD DOWN","SOFT DROP");
    controls_face_row(314,SCE_CTRL_CIRCLE|SCE_CTRL_CROSS|SCE_CTRL_SQUARE,"ROTATE");
    controls_row(339,pause_key,"PAUSE / RESUME");
#if defined(T64V_TV_TEST_M747) && defined(T64V_ATTACK_CONTROLS_M963)
    if(tv_test){
        text(156,374,"VITA TV MULTIPLAYER",3,GOLD);
        controls_row(399,"R1","SEND ATTACK");
        controls_face_row(424,SCE_CTRL_TRIANGLE,"CHANGE TARGET");
    }
#endif
    controls_row(454,exit_keys,"HOLD TO EXIT");
}


/* Vita-specific controls, presented with the same original font and
 * backdrop as Options. Face buttons remain the PlayStation symbols. */
static void ui_control_row_m1006(int y,const char *keys,const char *action)
{
    ui_text_m1006(220.0f,(float)(y+3),keys,1.35f,WHITE);
    ui_text_m1006(520.0f,(float)(y+3),action,1.35f,WHITE);
}
static void ui_control_face_m1006(int y,uint32_t buttons,const char *action)
{
    (void)draw_face_buttons(215,y,buttons);
    ui_text_m1006(520.0f,(float)(y+3),action,1.35f,WHITE);
}
static void ui_face_hint_m1006(int x,int y,uint32_t buttons,const char *action)
{
    int end=draw_face_buttons(x,y,buttons);
    ui_text_m1006((float)end,(float)(y+3),action,1.20f,WHITE);
}
static bool ui_compact_tv_controls_m1007(void)
{
#if defined(T64V_TV_TEST_M747) && defined(T64V_ATTACK_CONTROLS_M963)
    return tv_test!=0;
#else
    return false;
#endif
}
static void ui_draw_controls_m1006(void)
{
    const char *pause="START",*exit_keys="L R SELECT";
#ifdef T64V_TV_TEST_M747
    if(tv_test){pause="START OR OPTIONS";exit_keys="L1 R1 SELECT SHARE";}
#endif
    const bool compact=ui_compact_tv_controls_m1007();
    uint32_t section=ui_color_m1006(loop.menu.style.palette.alternate_rgba);
    ui_text_m1006(220,compact?123:126,"MENUS",1.65f,section);
    ui_control_row_m1006(compact?145:154,"D PAD","NAVIGATE");
    ui_control_face_m1006(compact?168:179,SCE_CTRL_CIRCLE,"CONFIRM");
    ui_control_face_m1006(compact?191:204,SCE_CTRL_CROSS|SCE_CTRL_SQUARE,"BACK");
    ui_text_m1006(220,compact?216:236,"PLAY",1.65f,section);
    ui_control_row_m1006(compact?240:264,"D PAD LEFT RIGHT","MOVE");
    ui_control_row_m1006(compact?263:289,"D PAD DOWN","SOFT DROP");
    ui_control_face_m1006(compact?286:314,SCE_CTRL_CIRCLE|SCE_CTRL_CROSS|SCE_CTRL_SQUARE,"ROTATE");
    ui_control_row_m1006(compact?309:339,pause,"PAUSE RESUME");
#if defined(T64V_TV_TEST_M747) && defined(T64V_ATTACK_CONTROLS_M963)
    if(compact){
        ui_text_m1006(220,337,"VITA TV MULTIPLAYER",1.65f,section);
        ui_control_row_m1006(361,"R1","SEND ATTACK");
        ui_control_face_m1006(384,SCE_CTRL_TRIANGLE,"CHANGE TARGET");
    }
#endif
    ui_control_row_m1006(compact?410:393,exit_keys,"HOLD TO EXIT");
}

/* Context B's fifth authenticated original backdrop is the original
 * Sensor Check page, including its rendered head and earlobe clip. */
static vita2d_texture *sensor_history_texture_m1004(void)
{
    if(owner.hook_mask!=15U)return NULL;
    vita2d_texture *texture=vita2d_create_empty_texture(320,240);
    if(!texture)return NULL;
    const unsigned stride=vita2d_texture_get_stride(texture);
    uint8_t *pixels=vita2d_texture_get_datap(texture);
    if(vita2d_texture_get_width(texture)!=320U||vita2d_texture_get_height(texture)!=240U||
       vita2d_texture_get_format(texture)!=SCE_GXM_TEXTURE_FORMAT_A8B8G8R8||
       !pixels||stride>UINT32_MAX/240U||
       t64v_sensor_history_decode_m1004(owner.b_data.source[4],
            sizeof(owner.b_data.source[4]),pixels,stride,(size_t)stride*240U)||
       t64v_sensor_history_remove_grid_m1005(pixels,stride,(size_t)stride*240U)){
        vita2d_free_texture(texture);return NULL;
    }
    vita2d_texture_set_filters(texture,SCE_GXM_TEXTURE_FILTER_POINT,SCE_GXM_TEXTURE_FILTER_POINT);
    return texture;
}

static void sensor_history_text_m1004(int x,int y,const char *label,int scale,uint32_t color)
{
    if(ui_font_m1006){
        const float size=scale==3?2.0f:1.20f;
        ui_text_m1006((float)(x+2),(float)(y+2),label,size,0xff000000U);
        ui_text_m1006((float)x,(float)y,label,size,color);
    }else{
        text(x+2,y+2,label,scale,0xff000000U);
        text(x,y,label,scale,color);
    }
}

static void draw_sensor_history_m1004(const vita2d_texture *background)
{
    vita2d_draw_texture_scale(background,120.0f,2.0f,2.25f,2.25f);
    sensor_history_text_m1004(156,27,"ABOUT BIO SENSOR",3,GOLD);
    sensor_history_text_m1004(156,75,"THE ORIGINAL BIO SENSOR WAS AN",2,WHITE);
    sensor_history_text_m1004(156,100,"EARLOBE CLIP FOR THE N64 CONTROLLER.",2,WHITE);
    sensor_history_text_m1004(156,125,"YOUR PULSE COULD CHANGE WHICH",2,WHITE);
    sensor_history_text_m1004(156,150,"SPECIAL PIECES APPEARED.",2,WHITE);
    sensor_history_text_m1004(156,185,"BIO TETRIS ON VITA USES THE ORIGINAL",2,WHITE);
    sensor_history_text_m1004(156,210,"SENSOR FREE RULES. CHANGE THE PIECE",2,WHITE);
    sensor_history_text_m1004(156,235,"MIX WITH BIO PIECES IN OPTIONS.",2,WHITE);
}

/* Resume only after the guide's Back keys and menu inputs are released. */
static int show_menu_help(MenuHelpPage page)
{
    const uint32_t back=SCE_CTRL_TRIANGLE|SCE_CTRL_CROSS|SCE_CTRL_SQUARE;
    const uint32_t release_keys=back|SCE_CTRL_CIRCLE|SCE_CTRL_START|
        SCE_CTRL_UP|SCE_CTRL_DOWN|SCE_CTRL_LEFT|SCE_CTRL_RIGHT;
    uint32_t previous_held=back;
    const bool bio=page==MENU_HELP_BIO;
    ui_prepare_m1006();
    const bool original_ui=ui_font_m1006&&ui_background_m1006;
    vita2d_texture *history=bio?sensor_history_texture_m1004():NULL;
    bool closing=false;
    int result=0;
    for(;;){
        start_launcher_frame();
        draw_grid_pillars();
        if(bio&&history){
            draw_sensor_history_m1004(history);
        }else if(!bio&&original_ui){
            vita2d_draw_texture_scale(ui_background_m1006,120.0f,2.0f,2.25f,2.25f);
            ui_source_text_m1006(110,37,"CONTROLS",
                ui_color_m1006(loop.menu.style.palette.alternate_rgba));
            ui_draw_controls_m1006();
        }else{
            text(156,bio?70:54,bio?"ABOUT BIO SENSOR":"CONTROLS",4,GOLD);
            vita2d_draw_rectangle(156,bio?116:103,648,2,GOLD);
            if(bio){
                text(156,146,"THE ORIGINAL BIO SENSOR WAS AN",3,WHITE);
                text(156,178,"EARLOBE CLIP FOR THE N64 CONTROLLER.",3,WHITE);
                text(156,210,"YOUR PULSE COULD CHANGE WHICH",3,WHITE);
                text(156,242,"SPECIAL PIECES APPEARED.",3,WHITE);
                text(156,298,"BIO TETRIS ON VITA USES THE ORIGINAL",3,WHITE);
                text(156,330,"SENSOR FREE RULES. CHANGE THE PIECE",3,WHITE);
                text(156,362,"MIX WITH BIO PIECES IN OPTIONS.",3,WHITE);
            }else{
                draw_controls();
            }
        }
        if(ui_font_m1006&&(original_ui||(bio&&history)))
            ui_face_hint_m1006(bio?156:215,bio?(history?505:452):
                (ui_compact_tv_controls_m1007()?442:432),back,"BACK");
        else
            face_button_hint(bio?156:CONTROLS_FACE_X,bio?(history?505:452):500,back,"BACK",GOLD);
        vita2d_end_drawing();
        vita2d_swap_buffers();
        uint32_t held,current=buttons(release_keys,&held);
        if(exit_chord(current))break;
        if(closing){
            if(!held){result=1;break;}
        }else if(action_pressed(current,previous_held,SCE_CTRL_TRIANGLE)||
                 action_pressed(current,previous_held,SCE_CTRL_CROSS)||
                 action_pressed(current,previous_held,SCE_CTRL_SQUARE)){
            closing=true;
        }
        previous_held=held;
    }
    if(history){vita2d_wait_rendering_done();vita2d_free_texture(history);}
    return result;
}
#ifdef T64V_TEST_LAUNCHER_M671
int t64v_test_bio_history_m1004(void){return show_menu_help(MENU_HELP_BIO);}
int t64v_test_controls_original_m1006(void){return show_menu_help(MENU_HELP_CONTROLS);}
int t64v_test_prepare_original_ui_m1006(void)
{
    memset(&loop.menu,0,sizeof loop.menu);
    loop.menu.ready=loop.menu.text.ready=loop.menu.atlas.ready=loop.menu.style.ready=1;
    for(unsigned i=0;i<128;i++){
        loop.menu.text.selectors[i]=(uint8_t)(i==' '?0U:1U+i%39U);
        loop.menu.text.widths[i]=8U;
    }
    for(unsigned i=0;i<sizeof loop.menu.atlas.rgba8888;i++)
        loop.menu.atlas.rgba8888[i]=(uint8_t)(i*13U);
    loop.menu.style.palette.alternate_rgba=0x9f9fffffU;
    loop.menu.style.palette.normal_rgba=0x7f7f7fffU;
    loop.menu.style.palette.selected_rgba=0xffffffffU;
    owner.hook_mask=15;
    for(unsigned i=0;i<76800;i++)owner.b_data.source[2][i]=(uint8_t)i;
    for(unsigned i=0;i<256;i++){
        unsigned value=((i&31U)<<11)|(((i*3U)&31U)<<6)|(((i*7U)&31U)<<1)|(i&1U);
        owner.b_data.source[2][76800+2*i]=(uint8_t)(value>>8);
        owner.b_data.source[2][76801+2*i]=(uint8_t)value;
    }
    ui_prepare_m1006();
    return ui_font_m1006&&ui_background_m1006;
}
void t64v_test_release_original_ui_m1006(void)
{
    vita2d_wait_rendering_done();
    if(ui_font_m1006){vita2d_free_texture(ui_font_m1006);ui_font_m1006=NULL;}
    if(ui_background_m1006){vita2d_free_texture(ui_background_m1006);ui_background_m1006=NULL;}
    memset(&loop.menu,0,sizeof loop.menu);
}
#endif

static bool options_available(MenuHelpPage page)
{
    return page==MENU_HELP_CONTROLS||page==MENU_HELP_BIO||page==MENU_HELP_PAUSED_CONTROLS;
}


typedef struct {
    T64VRom *rom;
    T64VHighscoreSaveM524 *save;
    const char **directory;
    bool *temporary;
} OptionsContextM1003;

static void status(const char *message,int code,int wait);
static int store_pending_record(const char **directory,T64VHighscoreSaveM524 *save,bool *interrupted);

/* A fresh confirm is required after the menu's opening key is released.
 * Back cancels, and no save operation occurs until confirmation finishes. */
static int confirm_score_reset_m1003(bool all)
{
    const uint32_t keys=SCE_CTRL_CIRCLE|SCE_CTRL_CROSS|SCE_CTRL_SQUARE|SCE_CTRL_START|
        SCE_CTRL_UP|SCE_CTRL_DOWN|SCE_CTRL_LEFT|SCE_CTRL_RIGHT|
        SCE_CTRL_LTRIGGER|SCE_CTRL_RTRIGGER|SCE_CTRL_L1|SCE_CTRL_R1;
    uint32_t previous_held=keys;
    int choice=0;
    for(;;){
        start_launcher_frame();
        if(ui_font_m1006&&ui_background_m1006){
            ui_draw_background_m1006();
            ui_source_text_m1006(82,37,all?"ALL DEFAULT":"TOP 5 DEFAULT",
                ui_color_m1006(loop.menu.style.palette.alternate_rgba));
            ui_text_m1006(220,180,all?"ALL SCORES AND SETTINGS":"ALL TOP 5 SCORES",1.55f,WHITE);
            ui_text_m1006(220,220,"WILL BE RESET.",1.55f,WHITE);
            ui_text_m1006(220,270,"THIS CANNOT BE UNDONE.",1.55f,WHITE);
            ui_face_hint_m1006(220,390,SCE_CTRL_CIRCLE,"CONFIRM RESET");
            ui_face_hint_m1006(220,440,SCE_CTRL_CROSS|SCE_CTRL_SQUARE,"CANCEL");
        }else{
            draw_grid_pillars();
            text(156,70,all?"ALL DEFAULT":"TOP 5 DEFAULT",4,GOLD);
            vita2d_draw_rectangle(144,116,672,2,GOLD);
            text(156,180,all?"ALL SCORES AND SETTINGS":"ALL TOP 5 SCORES",3,WHITE);
            text(156,220,"WILL BE RESET.",3,WHITE);
            text(156,270,"THIS CANNOT BE UNDONE.",3,WHITE);
            face_button_hint(156,390,SCE_CTRL_CIRCLE,"CONFIRM RESET",GOLD);
            face_button_hint(156,440,SCE_CTRL_CROSS|SCE_CTRL_SQUARE,"CANCEL",WHITE);
        }
        vita2d_end_drawing();vita2d_swap_buffers();
        uint32_t held,current=buttons(keys,&held);
        if(exit_chord(current))return -1;
        if(choice){
            /* Back wins until every confirmation key is released. */
            if(held&(SCE_CTRL_CROSS|SCE_CTRL_SQUARE))choice=1;
            if(!held)return choice==2;
        }else if(action_pressed(current,previous_held,SCE_CTRL_CROSS)||
                 action_pressed(current,previous_held,SCE_CTRL_SQUARE)){
            choice=1;
        }else if(action_pressed(current,previous_held,SCE_CTRL_CIRCLE)){
            choice=2;
        }
        previous_held=held;
    }
}

static int show_top5_m1003(const T64VHighscoreSaveM524 *save)
{
    const uint32_t keys=SCE_CTRL_CROSS|SCE_CTRL_SQUARE|SCE_CTRL_CIRCLE|SCE_CTRL_START|
        SCE_CTRL_UP|SCE_CTRL_DOWN|SCE_CTRL_LEFT|SCE_CTRL_RIGHT|
        SCE_CTRL_LTRIGGER|SCE_CTRL_RTRIGGER|SCE_CTRL_L1|SCE_CTRL_R1;
    static const char *const categories[]={"TETRIS","GIGA TETRIS","BIO TETRIS"};
    unsigned category=0,mode=0;
    uint32_t previous_held=keys;
    bool closing=false;
    for(;;){
        T64VScoreRowM1003 rows[5];
        for(unsigned i=0;i<5;i++)
            if(t64v_session_save_score_m1003(save,category,mode,i,&rows[i]))return 0;
        start_launcher_frame();
        char label[24];
        if(ui_font_m1006&&ui_background_m1006){
            ui_draw_background_m1006();
            uint32_t heading=ui_color_m1006(loop.menu.style.palette.alternate_rgba);
            ui_source_text_m1006(82,37,"TOP5 DISPLAY",heading);
            ui_text_m1006(220,140,categories[category],1.45f,WHITE);
            (void)snprintf(label,sizeof label,"TYPE %c",'A'+(int)mode);
            ui_text_m1006(630,140,label,1.45f,WHITE);
            ui_text_m1006(220,175,"RANK",1.25f,heading);ui_text_m1006(315,175,"NAME",1.25f,heading);
            ui_text_m1006(440,175,"SCORE",1.25f,heading);ui_text_m1006(680,175,"LV",1.25f,heading);
            for(unsigned i=0;i<5;i++){
                const int y=205+39*(int)i;
                (void)snprintf(label,sizeof label,"%u",i+1);ui_text_m1006(235,(float)y,label,1.5f,WHITE);
                ui_text_m1006(315,(float)y,rows[i].initials,1.5f,WHITE);
                (void)snprintf(label,sizeof label,"%9u",(unsigned)rows[i].score);ui_text_m1006(440,(float)y,label,1.5f,WHITE);
                (void)snprintf(label,sizeof label,"%02u",rows[i].level);ui_text_m1006(680,(float)y,label,1.5f,WHITE);
            }
            ui_text_m1006(220,420,"LEFT RIGHT GAME",1.15f,WHITE);
            ui_text_m1006(475,420,"UP DOWN TYPE",1.15f,WHITE);
            ui_face_hint_m1006(220,490,SCE_CTRL_CROSS|SCE_CTRL_SQUARE,"BACK");
        }else{
            draw_grid_pillars();
            text(156,70,"TOP 5 DISPLAY",4,GOLD);
            vita2d_draw_rectangle(144,116,672,2,GOLD);
            text(156,132,categories[category],3,GOLD);
            (void)snprintf(label,sizeof label,"TYPE %c",'A'+(int)mode);
            text(660,132,label,3,GOLD);
            text(156,174,"RANK",2,WHITE);text(282,174,"NAME",2,WHITE);
            text(448,174,"SCORE",2,WHITE);text(702,174,"LV",2,WHITE);
            for(unsigned i=0;i<5;i++){
                const int y=205+39*(int)i;
                (void)snprintf(label,sizeof label,"%u",i+1);text(168,y,label,3,WHITE);
                text(282,y,rows[i].initials,3,WHITE);
                (void)snprintf(label,sizeof label,"%9u",(unsigned)rows[i].score);text(448,y,label,3,WHITE);
                (void)snprintf(label,sizeof label,"%02u",rows[i].level);text(702,y,label,3,WHITE);
            }
            text(156,420,"LEFT / RIGHT  GAME",2,WHITE);
            text(456,420,"UP / DOWN  TYPE",2,WHITE);
            face_button_hint(156,480,SCE_CTRL_CROSS|SCE_CTRL_SQUARE,"BACK",GOLD);
        }
        vita2d_end_drawing();vita2d_swap_buffers();
        uint32_t held,current=buttons(keys,&held);
        if(exit_chord(current))return 0;
        if(closing){
            if(!held)return 1;
        }else if(action_pressed(current,previous_held,SCE_CTRL_CROSS)||
                 action_pressed(current,previous_held,SCE_CTRL_SQUARE))closing=true;
        else if(action_pressed(current,previous_held,SCE_CTRL_LEFT))category=(category+2U)%3U;
        else if(action_pressed(current,previous_held,SCE_CTRL_RIGHT))category=(category+1U)%3U;
        else if(action_pressed(current,previous_held,SCE_CTRL_UP))mode=(mode+2U)%3U;
        else if(action_pressed(current,previous_held,SCE_CTRL_DOWN))mode=(mode+1U)%3U;
        previous_held=held;
    }
}

static int reset_options_m1003(OptionsContextM1003 *ctx,bool all,bool *show_fps,
    bool *music_muted,bool *bio_reverse,uint32_t *original)
{
    if(!ctx || !ctx->rom || !ctx->save || !ctx->directory || !ctx->temporary)return -1;
    int rc=t64v_session_save_stage_options_m1002(ctx->save,*bio_reverse,*original);
    if(rc<0)return rc;
    rc=t64v_session_save_stage_defaults_m1003(ctx->rom,ctx->save,all?1U:0U);
    if(rc<0)return rc;
    bool interrupted=false;
    rc=store_pending_record(ctx->directory,ctx->save,&interrupted);
    if(interrupted && !*ctx->directory)*ctx->temporary=true;
    if(rc)return rc;
    if(all){
        *bio_reverse=false;*original=0;
        if(music_muted)*music_muted=false;
#ifdef T64V_FPS_DEFAULT_OFF
        *show_fps=false;
#else
        *show_fps=true;
#endif
    }
    return 0;
}

static int show_options(bool *show_fps,bool *music_muted,bool *bio_reverse,uint32_t *original,
    OptionsContextM1003 *ctx)
{
    const uint32_t keys=SCE_CTRL_SELECT|SCE_CTRL_START|SCE_CTRL_TRIANGLE|SCE_CTRL_CROSS|
        SCE_CTRL_SQUARE|SCE_CTRL_CIRCLE|SCE_CTRL_UP|SCE_CTRL_DOWN|SCE_CTRL_LEFT|SCE_CTRL_RIGHT|
        SCE_CTRL_LTRIGGER|SCE_CTRL_RTRIGGER|SCE_CTRL_L1|SCE_CTRL_R1;
    enum { ROW_BIO,ROW_SENSOR,ROW_TOP5,ROW_TOP_DEFAULT,ROW_ALL_DEFAULT,
           ROW_MUSIC,ROW_FPS,ROW_EXIT };
    const struct {
        const char *label;
        bool *setting;
        const char *off,*on;
    } rows[]={
        {"BIO PIECES",bio_reverse,"NORMAL","REVERSE"},
        {"SENSOR CHECK",NULL,"INFO",NULL},
        {"TOP5 DISPLAY",NULL,"VIEW",NULL},
        {"TOP5 DEFAULT",NULL,"RESET",NULL},
        {"ALL DEFAULT",NULL,"RESET",NULL},
        {"MUSIC",music_muted,"ON","OFF"},
        {"FPS DISPLAY",show_fps,"OFF","ON"},
        {"EXIT",NULL,"",NULL}
    };
    /* The row order is the original N64 menu and scene byte order. */
    static const struct { const char *label,*off,*on; } gameplay[]={
        {"ROTATE BUTTON","NORMAL","REVERSE"},
        {"LINE MOVE","SMOOTH","LINE"},
        {"DOWN GUIDE","OFF","ON"},
        {"ROTATE CENTER","OFF","ON"},
        {"DOUBLE TURN","OFF","ON"},
        {"OFFSET TURN","OFF","ON"},
        {"RANDOM COLOR","OFF","ON"},
        {"RANDOM ANGLE","OFF","ON"}
    };
    unsigned order[sizeof rows/sizeof *rows],count=0;
    for(unsigned i=0;i<sizeof rows/sizeof *rows;i++)
        if(i!=ROW_MUSIC||music_muted)order[count++]=i;
    const unsigned game_count=sizeof gameplay/sizeof *gameplay;
    unsigned page=0,selected[2]={0,0};
    uint32_t previous_held=keys;
    bool closing=false;
    ui_prepare_m1006();
    const bool original_ui=ui_font_m1006&&ui_background_m1006;
    for(;;){
        start_launcher_frame();
        if(original_ui){
            ui_draw_background_m1006();
            const uint32_t title=ui_color_m1006(loop.menu.style.palette.alternate_rgba);
            const uint32_t normal=ui_color_m1006(loop.menu.style.palette.normal_rgba);
            const uint32_t chosen=ui_color_m1006(loop.menu.style.palette.selected_rgba);
            ui_source_text_m1006(110,37,page?"OPTION PAGE2":"OPTION PAGE1",title);
            if(!page){
                for(unsigned i=0;i<count;i++){
                    const unsigned row=order[i];
                    const uint32_t color=selected[0]==i?chosen:normal;
                    const int y=64+16*(int)i;
                    ui_source_text_m1006(56,y,rows[row].label,color);
                    if(rows[row].setting)
                        ui_source_text_m1006(192,y,*rows[row].setting?rows[row].on:rows[row].off,color);
                }
            }else{
                for(unsigned i=0;i<=game_count;i++){
                    const uint32_t color=selected[1]==i?chosen:normal;
                    const int y=56+16*(int)i;
                    ui_source_text_m1006(56,y,i==game_count?"EXIT":gameplay[i].label,color);
                    if(i<game_count)
                        ui_source_text_m1006(192,y,(*original&(1U<<i))?gameplay[i].on:gameplay[i].off,color);
                }
                ui_text_m1006(238,476,"CHANGES APPLY NEXT ROUND",1.05f,WHITE);
            }
            ui_text_m1006(170,500,"L R PAGE",1.20f,WHITE);
            ui_face_hint_m1006(370,497,SCE_CTRL_CIRCLE,"SELECT");
            ui_face_hint_m1006(555,497,SCE_CTRL_CROSS|SCE_CTRL_SQUARE,"BACK");
        }else{
            draw_grid_pillars();
            text(156,70,page?"OPTIONS  PAGE 2":"OPTIONS  PAGE 1",4,GOLD);
            vita2d_draw_rectangle(144,116,672,2,GOLD);
            if(!page){
                for(unsigned i=0;i<count;i++){
                    const unsigned row=order[i];
                    const int y=136+36*(int)i;
                    const bool active=selected[0]==i;
                    const uint32_t color=active?GOLD:WHITE;
                    const char *value=rows[row].setting?
                        (*rows[row].setting?rows[row].on:rows[row].off):rows[row].off;
                    if(active)vita2d_draw_rectangle(144,(float)(y-6),672,31,0xff211b17U);
                    text(156,y,rows[row].label,2,color);text(676,y,value,2,color);
                }
            }else{
                for(unsigned i=0;i<=game_count;i++){
                    const int y=130+31*(int)i;
                    const bool active=selected[1]==i;
                    const uint32_t color=active?GOLD:WHITE;
                    if(active)vita2d_draw_rectangle(144,(float)(y-5),672,28,0xff211b17U);
                    text(156,y,i==game_count?"EXIT":gameplay[i].label,2,color);
                    if(i<game_count)text(676,y,(*original&(1U<<i))?gameplay[i].on:gameplay[i].off,2,color);
                }
                text(156,422,"GAMEPLAY CHANGES APPLY NEXT ROUND",2,WHITE);
            }
            text(156,454,"L / R  PAGE",2,WHITE);
            text(360,454,"D PAD  MOVE",2,WHITE);
            face_button_hint(610,448,SCE_CTRL_CIRCLE,"SELECT",WHITE);
            face_button_hint(156,490,SCE_CTRL_CROSS|SCE_CTRL_SQUARE,"BACK",GOLD);
        }
        vita2d_end_drawing();
        vita2d_swap_buffers();

        uint32_t held,current=buttons(keys,&held);
        if(exit_chord(current))return 0;
        if(closing){
            if(!held)return 1;
        }else if(action_pressed(current,previous_held,SCE_CTRL_CROSS)||
                 action_pressed(current,previous_held,SCE_CTRL_SQUARE)){
            closing=true;
        }else if(action_pressed(current,previous_held,SCE_CTRL_LTRIGGER)||
                 action_pressed(current,previous_held,SCE_CTRL_RTRIGGER)||
                 action_pressed(current,previous_held,SCE_CTRL_L1)||
                 action_pressed(current,previous_held,SCE_CTRL_R1)){
            page^=1U;
        }else if(action_pressed(current,previous_held,SCE_CTRL_UP)){
            const unsigned limit=page?game_count+1U:count;
            selected[page]=selected[page]==0?limit-1:selected[page]-1;
        }else if(action_pressed(current,previous_held,SCE_CTRL_DOWN)){
            const unsigned limit=page?game_count+1U:count;
            selected[page]=selected[page]+1==limit?0U:selected[page]+1;
        }else{
            const bool confirm=action_pressed(current,previous_held,SCE_CTRL_CIRCLE)||
                action_pressed(current,previous_held,SCE_CTRL_START);
            const bool direction=action_pressed(current,previous_held,SCE_CTRL_LEFT)||
                action_pressed(current,previous_held,SCE_CTRL_RIGHT);
            if(page){
                if(selected[1]==game_count){if(confirm)closing=true;}
                else if(confirm||direction)*original^=1U<<selected[1];
            }else{
                const unsigned action=order[selected[0]];
                if(action==ROW_EXIT){if(confirm)closing=true;}
                else if(rows[action].setting&&(confirm||direction))
                    *rows[action].setting=!*rows[action].setting;
                else if(confirm&&ctx){
                    if(action==ROW_SENSOR){
                        if(!show_menu_help(MENU_HELP_BIO))return 0;
                    }else if(action==ROW_TOP5){
                        if(!show_top5_m1003(ctx->save))return 0;
                    }else if(action==ROW_TOP_DEFAULT||action==ROW_ALL_DEFAULT){
                        const bool all=action==ROW_ALL_DEFAULT;
                        const int choice=confirm_score_reset_m1003(all);
                        if(choice<0)return 0;
                        if(choice){
                            const int rc=reset_options_m1003(ctx,all,show_fps,music_muted,bio_reverse,original);
                            if(rc){status("RESET FAILED",rc,1);return 0;}
                        }
                    }
                    previous_held=keys;
                    continue;
                }
            }
        }
        previous_held=held;
    }
}

#ifdef T64V_TEST_LAUNCHER_M671
int t64v_test_options_m988(bool *show_fps,bool *music_muted,bool *bio_reverse)
{
    uint32_t original=0;
    return show_options(show_fps,music_muted,bio_reverse,&original,NULL);
}
int t64v_test_original_options_m1001(bool *show_fps,bool *music_muted,bool *bio_reverse,uint32_t *original)
{
    return show_options(show_fps,music_muted,bio_reverse,original,NULL);
}
int t64v_test_options_page1_m1003(bool *fps,bool *music,bool *bio,uint32_t *options,
    T64VRom *rom,T64VHighscoreSaveM524 *save,const char **directory,bool *temporary)
{
    OptionsContextM1003 ctx={rom,save,directory,temporary};
    return show_options(fps,music,bio,options,&ctx);
}
#endif

static void status(const char *message,int code,int wait)
{
    char line[32];
    /* Signed statuses are represented as their exact unsigned hex bits. */
    (void)snprintf(line,sizeof(line),"CODE %08X",(unsigned)code);
    do{
        start_launcher_frame();
        text(40,40,"T64V SOURCE DEV",3,GOLD);
        text(40,100,message,3,WHITE);text(40,140,line,2,WHITE);
        if(wait)text(40,200,"L R SELECT TO EXIT",2,GOLD);
        for(unsigned i=0;i<7;i++)if(error_detail[i][0])text(40,248+32*(int)i,error_detail[i],2,WHITE);
        vita2d_end_drawing();vita2d_swap_buffers();
    }while(wait&&!exit_requested());
}
static void recovery_screen(vita2d_texture *grid,const char *title,int code,bool saving,uint32_t primary_button)
{
    const char *exit_hint=saving?"L R SELECT TO EXIT WITHOUT SAVING":"L R SELECT TO EXIT";
#ifdef T64V_TV_TEST_M747
    if(tv_test)exit_hint="L1 R1 SELECT / SHARE TO EXIT";
#ifdef T64V_VITA_TV_SAVES
    if(tv_test&&saving)exit_hint="L1 R1 SELECT TO EXIT WITHOUT SAVING";
#endif
#endif
    start_frame_with_background(grid);
    vita2d_draw_rectangle(96,82,768,380,0xff100d0bU);
    vita2d_draw_rectangle(120,115,720,2,GOLD);
    text(120,139,title,4,GOLD);
    text(120,204,error_detail[0],3,WHITE);
    text(120,242,error_detail[1],3,WHITE);
    face_button_hint(120,299,primary_button,error_detail[2],GOLD);
    if(primary_button==SCE_CTRL_CIRCLE)
        face_button_hint(120,335,SCE_CTRL_TRIANGLE,error_detail[3],GOLD);
    text(120,368,error_detail[4],2,WHITE);
    text(120,398,exit_hint,2,WHITE);
    if(code){
        char line[16];
        (void)snprintf(line,sizeof(line),"CODE %08X",(unsigned)code);
        text(676,398,line,2,WHITE);
    }
    vita2d_end_drawing();
    vita2d_swap_buffers();
}

static int rom_startup_error(vita2d_texture *grid,int code)
{
    const char *title;
    const char *action;
    switch(code){
    case 0:
        title="ROM FILE MISSING";
        action="COPY YOUR JAPANESE TETRIS 64 ROM TO";
        break;
    case -1:
        title="ROM VERIFICATION FAILED";
        action="PUT A SUPPORTED JAPANESE ROM IN";
        break;
    case T64V_ROM_LOCATOR_FILE_UNREADABLE:
        title="ROM FILE UNREADABLE";
        action="CHECK THE ROM COPY IN VITASHELL UNDER";
        break;
    default:
        title="ROM FOLDER UNREADABLE";
        action="OPEN OR CREATE THIS FOLDER IN VITASHELL";
        break;
    }
    snprintf(error_detail[0],sizeof error_detail[0],"%s",action);
    snprintf(error_detail[1],sizeof error_detail[1],"UX0:/DATA/T64V");
    snprintf(error_detail[2],sizeof error_detail[2],"RETRY ROM CHECK");
    uint32_t previous_held=SCE_CTRL_TRIANGLE;
    for(;;){
        recovery_screen(grid,title,code,false,SCE_CTRL_TRIANGLE);
        uint32_t held,current=buttons(SCE_CTRL_TRIANGLE,&held);
        if(exit_chord(current))return 0;
        if(action_pressed(current,previous_held,SCE_CTRL_TRIANGLE))return 1;
        previous_held=held;
    }
}
/* Release both keys before retrying or returning to play. */
static uint32_t wait_for_score_action(vita2d_texture *grid,const char *title,int code,bool saving)
{
    const uint32_t actions=SCE_CTRL_CIRCLE|SCE_CTRL_TRIANGLE;
    uint32_t previous_held=actions,confirmed=0;
    for(;;){
        recovery_screen(grid,title,code,saving,SCE_CTRL_CIRCLE);
        uint32_t held,current=buttons(actions,&held);
        if(exit_chord(current))return 0;
        if(confirmed){
            if(!held)return confirmed;
        }else if(action_pressed(current,previous_held,SCE_CTRL_CIRCLE)||
                 action_pressed(current,previous_held,SCE_CTRL_TRIANGLE)){
            confirmed=current;
        }
        previous_held=held;
    }
}

static uint32_t score_startup_action(vita2d_texture *grid)
{
    snprintf(error_detail[0],sizeof error_detail[0],"COULD NOT READ SCORES IN");
    snprintf(error_detail[1],sizeof error_detail[1],"UX0:/DATA/T64V");
    snprintf(error_detail[2],sizeof error_detail[2],"PLAY WITH TEMPORARY SAVE");
    snprintf(error_detail[3],sizeof error_detail[3],"RETRY SCORE LOAD");
    snprintf(error_detail[4],sizeof error_detail[4],"SCORES AND SETTINGS WILL NOT BE SAVED");
    return wait_for_score_action(grid,"SCORES UNAVAILABLE",T64V_COLD_SCORE_LOAD_FAILED,false);
}

/* Keep the pending RAM image available for retry or temporary play. */
static int store_pending_record(const char **directory,T64VHighscoreSaveM524 *save,bool *interrupted)
{
    if(!*directory||save->operation_flag!=2)return 0;
    int rc;
    while((rc=t64v_session_save_store_m550(*directory,save))!=0){
        *interrupted=true;
        snprintf(error_detail[0],sizeof error_detail[0],"CHECK STORAGE IN VITASHELL UNDER");
        snprintf(error_detail[1],sizeof error_detail[1],"UX0:/DATA/T64V");
        snprintf(error_detail[2],sizeof error_detail[2],"RETRY SAVE");
        snprintf(error_detail[3],sizeof error_detail[3],"KEEP PLAYING");
        snprintf(error_detail[4],sizeof error_detail[4],"CHANGES LAST UNTIL YOU EXIT");
        uint32_t action=wait_for_score_action(NULL,"SAVE FAILED",rc,true);
        if(!action)return rc;
        memset(error_detail,0,sizeof error_detail);
        if(action==SCE_CTRL_TRIANGLE){
            *directory=NULL;
            return 0;
        }
    }
    return 0;
}

static void describe_update_stop(const T64VColdSessionM613 *s,const T64VVitaColdReportM614 *r,
    const T64VMenuWorkspaceM675 *menu,const T64VLiveWorkspaceM673 *live)
{
    int board=s->state==T64V_COLD_LIVE_M613||s->state==T64V_COLD_PUBLISHED_M613;
    const uint8_t *scene=board?s->frame.setup.scene:s->boot.worker.scene;
    if(board){
        T64VLiveErrorM715 detail=t64v_live_workspace_error_m715(live);
        snprintf(error_detail[6],64,"LIVE STEP %u RAW %08X",detail.stage,(unsigned)detail.code);
        snprintf(error_detail[0],64,"STATE %u PC %08X ENTRY %08X",(unsigned)s->state,
            (unsigned)s->frame.worker.stop_pc,(unsigned)s->frame.entry.source_stop_pc);
        snprintf(error_detail[2],64,"SEL %u SUB %u LATCH %08X SEED %08X",
            (unsigned)(uint16_t)t64v_read_be16(scene+28),(unsigned)(uint16_t)t64v_read_be16(scene+70),
            (unsigned)s->frame.entry.parent.source_after_jal_register_a0,(unsigned)s->frame.finish.global_seed);
    }else{
        T64VMenuErrorM688 detail=t64v_menu_workspace_error_m688(menu);
        snprintf(error_detail[0],64,"STATE %u MENU",(unsigned)s->state);
        snprintf(error_detail[2],64,"STEP %u RAW %08X",detail.stage,(unsigned)detail.code);
    }
    snprintf(error_detail[1],64,"PHASE %u NEXT %u SET %u",
        (unsigned)(uint16_t)t64v_read_be16(scene+20),(unsigned)(uint16_t)t64v_read_be16(scene+22),
        (unsigned)(uint16_t)t64v_read_be16(scene+44));
    snprintf(error_detail[3],64,"QUEUE %08X BUSY %08X FADE %u",(unsigned)s->service.queued_resource,
        (unsigned)s->service.render.transition.gate.busy,(unsigned)s->service.render.transition.gate.counter);
    if(r->failed_pad_valid)
        snprintf(error_detail[4],64,"MAPPED %04X PAD ERR %u",(unsigned)r->failed_pad.button,(unsigned)r->failed_pad.error);
    else snprintf(error_detail[4],64,"NO PAD SAMPLE");
    snprintf(error_detail[5],64,"POLL %u TRY %u OK %u",(unsigned)s->clock.poll_count,
        (unsigned)r->attempted,(unsigned)r->completed);
#ifdef T64V_TV_TEST_M747
    if(tv_test){
        /* M745 is not the persistent M673/M675 workspace route.
         * Never present a stale workspace error stage as TV evidence. */
        snprintf(error_detail[6],64,"TV RUNTIME RAW %08X",(unsigned)r->update_status);
        if(!board)snprintf(error_detail[2],64,"TV MULTIPLAYER");
        if(r->failed_pad_valid)
            snprintf(error_detail[4],64,"PORT 1 %04X PAD ERR %u",(unsigned)r->failed_pad.button,(unsigned)r->failed_pad.error);
    }
#endif
}
#ifndef T64V_RELEASE_CLEAN
static void timing_row(unsigned row,const char *label,unsigned us,int decimal)
{
    char line[16];
    if(decimal){
        unsigned tenths=us/100U+(us%100U>=50U);
        if(tenths>999U)tenths=999U;
        (void)snprintf(line,sizeof(line),"%s %u.%u",label,tenths/10U,tenths%10U);
    }else{
        unsigned ms=us/1000U+(us%1000U>=500U);
        if(ms>999U)ms=999U;
        (void)snprintf(line,sizeof(line),"%s %uMS",label,ms);
    }
    vita2d_draw_rectangle(844,(float)(36+24*row),116,20,0xff000000U);
    text(848,38+24*(int)row,line,2,GOLD);
}
#endif
typedef struct {
#ifndef T64V_RELEASE_CLEAN
    unsigned profile_visible;
#endif
    bool show_fps,temporary_scores;
} LauncherOverlay;

static void overlay(const T64VVitaColdLoopM614 *m,const T64VColdSessionM613 *s,void *ctx)
{
    const LauncherOverlay *display=ctx;
    draw_grid_pillars();
    MenuHelpPage help=menu_help_page(s);
    if(help==MENU_HELP_BIO){
        const char *label="ABOUT BIO SENSOR";
        const int x=480-(FACE_BUTTON_STEP+12*(int)strlen(label))/2;
        vita2d_draw_rectangle(306,480,348,34,0xff100d0bU);
        text(draw_face_buttons(x,486,SCE_CTRL_TRIANGLE),490,label,2,GOLD);
    }else if(help!=MENU_HELP_NONE){
        vita2d_draw_rectangle(842,474,116,54,0xff100d0bU);
        draw_face_button(900,490,SCE_CTRL_TRIANGLE);
        text(854,505,"CONTROLS",2,GOLD);
    }
    if(options_available(help)){
        const char *key="SELECT";
#ifdef T64V_TV_TEST_M747
        if(tv_test)key="SEL/SHARE";
#endif
        vita2d_draw_rectangle(842,404,116,54,0xff100d0bU);
        if(t64v_vita_options_selected_m989(s))
            draw_face_button(900,419,SCE_CTRL_CIRCLE);
        else
            text(900-6*(int)strlen(key),413,key,2,GOLD);
        text(858,435,"OPTIONS",2,GOLD);
    }
    if(display&&display->temporary_scores&&help!=MENU_HELP_NONE){
        vita2d_draw_rectangle(4,474,112,54,0xff100d0bU);
        text(6,483,"TEMPORARY",2,GOLD);
        text(36,505,"SAVE",2,GOLD);
    }
    if(!display||display->show_fps){
        char fps[16];unsigned rate=m->telemetry.present_fps;
        if(rate>999)rate=999;
        if(m->telemetry.completed_windows)(void)snprintf(fps,sizeof(fps),"FPS %u",rate);
        else (void)snprintf(fps,sizeof(fps),"FPS");
        vita2d_draw_rectangle(4,4,112,20,0xff000000U);
        text(8,6,fps,2,GOLD);
    }
#ifndef T64V_RELEASE_CLEAN
    /* Latched developer overlay stays visible after buttons are released. */
    if(display&&display->profile_visible&&m->profile.windows){
        const char *names[]={"UPD","PRE","OUT"};
        for(unsigned i=0;i<T64V_PROFILE_CPU_SURFACE;i++)
            timing_row(i,names[i],m->profile.average[i],0);
        /* Keep both readings comparable to PRE from the same whole window.
         * A menu frame hides them until another timed window is complete. */
        if(m->prep_profile.surface_measured&&m->prep_profile.wait_measured&&
           m->profile.last_prep_samples==m->profile.last_samples){
            timing_row(T64V_PROFILE_CPU_SURFACE,"CPU",m->profile.average[T64V_PROFILE_CPU_SURFACE],1);
            timing_row(T64V_PROFILE_TEXTURE_WAIT,"WAIT",m->profile.average[T64V_PROFILE_TEXTURE_WAIT],1);
            if(m->profile.last_output_samples==m->profile.last_samples){
                timing_row(T64V_PROFILE_DRAW,"DRAW",m->profile.average[T64V_PROFILE_DRAW],1);
                timing_row(T64V_PROFILE_SWAP,"SWAP",m->profile.average[T64V_PROFILE_SWAP],1);
            }
        }
    }
#endif
}
static void reset_frame_timing(T64VVitaColdLoopM614 *loop,uint64_t now)
{
    (void)t64v_clock_init(&loop->clock,60,now);
    (void)t64v_telemetry_init(&loop->telemetry,now);
#ifndef T64V_RELEASE_CLEAN
    (void)t64v_frame_profile_init_m677(&loop->profile,now);
#endif
}

int main(void)
{
#ifdef T64V_STARTUP_TIMING
    StartupTiming startup = {.begin = sceKernelGetProcessTimeWide()};
    bool score_recovery_shown=false;
#endif
#ifdef T64V_FPS_DEFAULT_OFF
    LauncherOverlay display={0};
#else
    LauncherOverlay display={.show_fps=true};
#endif
#ifdef T64V_READY_MUSIC
    bool *music_muted=&scene_music.mute_music;
#else
    bool *music_muted=NULL;
#endif
    memset(error_detail,0,sizeof(error_detail));
#ifdef T64V_TV_TEST_M747
    tv_test=sceKernelGetModel()==SCE_KERNEL_MODEL_VITATV;
#endif
    sceCtrlSetSamplingMode(SCE_CTRL_MODE_DIGITAL);
    if(vita2d_init()!=1){sceKernelExitProcess(1);return 1;}
    vita2d_set_clear_color(0xff000000U);vita2d_set_vblank_wait(1);
    int rc=0,loop_ready=0,game_ready=0;
#ifdef T64V_LAUNCHER_MUSIC
    bool music_ready = false;
    SceneMusicRequest music_request = {.track = T64V_MUSIC_SEQUENCE_COUNT_M782};
#ifdef T64V_READY_SOURCE_EFFECTS_M842
    bool music_cache_safe_m842 = false;
#endif
    /* The native process runs main once. The lifecycle harness reuses it. */
    scene_music.mute_music=false;
    reset_scene_music();
#ifdef T64V_READY_SOURCE_EFFECTS_M842
    memset(&scene_source_fx_m842, 0, sizeof scene_source_fx_m842);
    scene_source_fx_ready_m842 = false;
    scene_source_fx_errors_m842 = 0;
#endif
#ifdef T64V_MUSIC_PROFILE_M835
    scene_profile_pending = false;
    t64v_music_profile_active_m835(false);
#endif
#endif
#ifdef T64V_TV_AUDIO_CHECK
    AudioCheck audio_check = {0};
    T64VVitaCue cue = T64V_VITA_CUE_NONE;
#endif
    vita2d_texture *startup_grid=create_grid(480,0);
    RomLoadingProgress loading={.grid=startup_grid};
    for(;;){
        loading.step=0;
        loading_screen(startup_grid,0);
#ifdef T64V_STARTUP_TIMING
        startup.rom_begin = sceKernelGetProcessTimeWide();
#endif
        rc=t64v_rom_open_in_directory_with_progress(
            DATA_DIR,path,sizeof(path),&rom,rom_verify_progress,&loading);
        if(rc==1)break;
        if(!rom_startup_error(startup_grid,rc)){
            if(!rc)rc=-1;
            goto done;
        }
        memset(error_detail,0,sizeof error_detail);
#ifdef T64V_STARTUP_TIMING
        /* Measure the new attempt from retry, excluding time on the error screen. */
        startup.begin = sceKernelGetProcessTimeWide();
#endif
    }
#ifdef T64V_STARTUP_TIMING
    startup.rom_end = sceKernelGetProcessTimeWide();
    startup.rom = rom.verification_timing;
#endif
    uint32_t samples[5];for(unsigned i=0;i<5;i++)samples[i]=(uint32_t)sceKernelGetProcessTimeWide();
    loading_screen(startup_grid,ROM_PROGRESS_STEPS);
#ifdef T64V_STARTUP_TIMING
    startup.loading_done = sceKernelGetProcessTimeWide();
#endif
    /* Keep the diagnostic TV launcher isolated from persistent scores. */
    const char *save_dir=DATA_DIR;
#if defined(T64V_TV_TEST_M747) && !defined(T64V_VITA_TV_SAVES)
    if(tv_test)save_dir=NULL;
#endif
#ifdef T64V_EARLY_SESSION_CACHE
    /* A failed optional fill leaves the verified file reader available. */
#ifdef T64V_STARTUP_TIMING
    startup.session_cache_ready = t64v_session_cache_m556(&rom) == T64V_ROM_OK;
#else
    (void)t64v_session_cache_m556(&rom);
#endif
#endif
    for(;;){
        rc=t64v_cold_launch_init_m670(&rom,samples,save_dir,&owner);
        if(rc!=T64V_COLD_SCORE_LOAD_FAILED||!save_dir)break;
#ifdef T64V_STARTUP_TIMING
        score_recovery_shown=true;
#endif
        uint32_t action=score_startup_action(startup_grid);
        if(!action)goto done;
        if(action==SCE_CTRL_CIRCLE){
            save_dir=NULL;
            display.temporary_scores=true;
        }
        memset(error_detail,0,sizeof error_detail);
        loading_screen(startup_grid,ROM_PROGRESS_STEPS);
    }
    if(rc){status("OWNER INIT STOP",rc,1);goto done;}
#ifdef T64V_STARTUP_TIMING
    startup.owner_ready = sceKernelGetProcessTimeWide();
#endif
    uint8_t scratch[32]={0};
    rc=t64v_vita_source_game_init_m667(&rom,scratch,&game);
    if(rc){status("GAME INIT STOP",rc,1);goto done;}
    game_ready=1;
    rc=t64v_vita_cold_loop_init_m624(&rom,&owner,60,sceKernelGetProcessTimeWide(),&loop);
    if(rc){status("LOOP INIT STOP",rc,1);goto done;}
    loop_ready=1;
    loop.launcher_ui=1;
    if(startup_grid){
        vita2d_wait_rendering_done();
        vita2d_free_texture(startup_grid);
        startup_grid=NULL;
    }
    grid_atlas=create_grid(T64V_GRID_W,1);
#ifdef T64V_STARTUP_TIMING
    startup.graphics_ready = sceKernelGetProcessTimeWide();
#endif
#ifdef T64V_LAUNCHER_MUSIC
    const int music_status = t64v_rom_music_bank_read(&rom, T64V_MUSIC_BANK_SEQUENCE,
                                                     scene_control, sizeof scene_control, &scene_bank);
    music_ready = music_status == 0;
#ifdef T64V_READY_SAMPLE_CACHE_M836
    if (music_ready) {
        int cache_rc = t64v_music_sample_cache_prepare_m836(&rom);
#ifdef T64V_READY_SOURCE_EFFECTS_M842
        /* Never add original effects when the accepted music sample cache
         * failed: that risks reviving ROM I/O stalls and crackling. */
        music_cache_safe_m842 = cache_rc == 0;
#endif
        if (cache_rc)
            fprintf(stderr, "Music cache unavailable: %d\n", cache_rc);
    }
#endif
    if (music_ready)
        music_request.disabled_tracks = check_scene_tracks(&rom);
    else
        fprintf(stderr, "Music bank: %d\n", music_status);
#ifdef T64V_SCENE_MUSIC_EFFECTS
    if (music_ready)
        music_request.enabled_cues = load_scene_effects(&rom);
#endif
#ifdef T64V_READY_SOURCE_EFFECTS_M842
    if (music_ready && music_cache_safe_m842) {
        int fx_rc = source_fx_load_m842(&rom);
        scene_source_fx_ready_m842 = fx_rc == 0;
        if (fx_rc)
            fprintf(stderr, "Original SFX disabled: %d\n", fx_rc);
    }
#endif
#endif
#ifdef T64V_TV_AUDIO_CHECK
    prepare_audio_check();
#endif
    /* Exclude initialization time from the first clock delta. */
    uint64_t now=sceKernelGetProcessTimeWide();
#ifdef T64V_STARTUP_TIMING
    startup.loop_begin = now;
#endif
    reset_frame_timing(&loop,now);
#ifndef T64V_RELEASE_CLEAN
    unsigned profile_held=0;
#endif
    uint32_t previous_menu_held=0;
    bool bio_reverse=owner.session.save.working[4]!=0,options_requested=false;
    uint32_t original_options=0;
    for(unsigned i=0;i<8;i++)original_options|=(uint32_t)owner.session.save.working[8+i]<<i;
    loop.bio_reverse=bio_reverse;
    loop.original_options=original_options;
    const uint32_t menu_keys=SCE_CTRL_TRIANGLE|SCE_CTRL_SELECT;
#ifndef T64V_RELEASE_CLEAN
    const uint32_t profile_chord=SCE_CTRL_LTRIGGER|SCE_CTRL_RTRIGGER|SCE_CTRL_TRIANGLE;
#endif
    for(;;){
#ifdef T64V_FRAME_PACING_M837
        uint64_t pacing_start = sceKernelGetProcessTimeWide();
#ifdef T64V_HEADROOM_M904
        if(scene_profile_pending&&t64v_headroom_close_m904(&scene_headroom,pacing_start)<0)
            scene_headroom_invalid=true;
#endif
#endif
        uint32_t menu_held;
        uint32_t b=buttons(menu_keys,&menu_held);if(exit_chord(b))break;
        const bool open_help=action_pressed(b,previous_menu_held,SCE_CTRL_TRIANGLE);
        const bool open_shortcut=action_pressed(b,previous_menu_held,SCE_CTRL_SELECT);
        previous_menu_held=menu_held;
        MenuHelpPage help=open_help||open_shortcut?menu_help_page(&owner.session):MENU_HELP_NONE;
        if(options_requested||(open_shortcut&&options_available(help))||(open_help&&help!=MENU_HELP_NONE)){
            const bool changing_options=options_requested||open_shortcut;
            const bool previous_bio=bio_reverse;
            const uint32_t previous_options=original_options;
            OptionsContextM1003 options_context={&rom,&owner.session.save,&save_dir,&display.temporary_scores};
            const int returned=changing_options?
                show_options(&display.show_fps,music_muted,&bio_reverse,&original_options,&options_context):show_menu_help(help);
            if(!returned)break;
            if(changing_options&&(bio_reverse!=previous_bio||original_options!=previous_options)){
                rc=t64v_session_save_stage_options_m1002(&owner.session.save,bio_reverse,original_options);
                if(rc<0){status("SETTINGS SAVE FAILED",rc,1);break;}
                bool save_interrupted=false;
                rc=store_pending_record(&save_dir,&owner.session.save,&save_interrupted);
                if(rc)break;
                if(save_interrupted&&!save_dir)display.temporary_scores=true;
            }
            options_requested=false;
            loop.bio_reverse=bio_reverse;
            loop.original_options=original_options;
            previous_menu_held=0;
            reset_frame_timing(&loop,sceKernelGetProcessTimeWide());
            continue;
        }
#ifdef T64V_TV_AUDIO_CHECK
        const unsigned allowed_cues = t64v_vita_audio_allowed(&owner.session);
        if (!(allowed_cues & audio_check.pending))
            audio_check.pending = T64V_VITA_CUE_NONE;
        if (!(allowed_cues & cue))
            cue = T64V_VITA_CUE_NONE;
        update_audio_check(&audio_check, tv_test && (b & AUDIO_CHECK_FLAG) != 0, cue);
#endif
#ifndef T64V_RELEASE_CLEAN
        unsigned held=(b&profile_chord)==profile_chord;
        if(held&&!profile_held)display.profile_visible^=1U;
        profile_held=held;
#endif
#ifdef T64V_BACKGROUND_PROFILE_M867
        scene_decode_us = 0;
        scene_decodes = 0;
#ifdef T64V_BACKGROUND_SCHED_M899
        scene_cache_hits=0;
#endif
#endif
        T64VVitaColdReportM614 report={0};
#ifdef T64V_TV_TEST_M747
        if(tv_test)rc=t64v_vita_source_frame_tv_present_m746(&rom,&owner,0,sceKernelGetProcessTimeWide(),&loop,&game,&report,overlay,&display);
        else
#endif
        rc=t64v_vita_source_frame_present_m671(&rom,&owner,0,sceKernelGetProcessTimeWide(),&loop,&game,&report,overlay,&display);
#ifdef T64V_FRAME_PACING_M837
        uint64_t pacing_after_present = sceKernelGetProcessTimeWide();
#endif
#ifdef T64V_STARTUP_TIMING
        if (!startup.presented && !rc && !report.update_status &&
            !report.draw_status && report.telemetry_status >= 0) {
            startup.first_frame = sceKernelGetProcessTimeWide();
            startup.presented = 1;
        }
#endif
        /* A later tick or a draw can fail after an earlier tick committed. */
        bool save_interrupted=false;
        int save_rc=store_pending_record(&save_dir,&owner.session.save,&save_interrupted);
        if(save_rc){rc=save_rc;break;}
        if(save_interrupted&&!save_dir)display.temporary_scores=true;
        if(rc||report.update_status||report.draw_status||report.telemetry_status<0){
            if(report.update_status){
                rc=report.update_status;
                describe_update_stop(&owner.session,&report,loop.menu_updates,loop.updates);
                status("UPDATE STOP",rc,1);
            }
            else if(report.draw_status){rc=report.draw_status;status("DRAW STOP",rc,1);}
            else{rc=rc?rc:report.telemetry_status;status("LOOP STOP",rc,1);}
            break;
        }
        options_requested=report.options_requested!=0;
#ifdef T64V_FRAME_PACING_M837
        uint64_t pacing_before_music = sceKernelGetProcessTimeWide();
#endif
#ifdef T64V_LAUNCHER_MUSIC
        if (music_ready)
            service_scene_music(&rom, &owner.session, &report, &music_request);
#endif
#ifdef T64V_FRAME_PACING_M837
        uint64_t pacing_after_music = sceKernelGetProcessTimeWide();
        if (music_ready && scene_profile_pending) {
            const uint8_t *scene = owner.session.frame.setup.scene;
            const bool active = owner.session.state == T64V_COLD_LIVE_M613 &&
                owner.session.frame.worker.stop_pc == 0x800151b0U &&
                t64v_read_be16(scene + 4) == 1 && !t64v_read_be16(scene + 70) &&
                scene_track(&owner.session, music_request.track) == scene_frame_pacing.track;
            if (t64v_frame_pacing_sample_m837(&scene_frame_pacing, active,
                    pacing_start, pacing_after_present, pacing_before_music,
                    pacing_after_music, report.schedule.simulation_ticks,
                    report.schedule.discarded_ticks) < 0) {
                fprintf(stderr, "Frame pacing sample invalid\n");
            }
#ifdef T64V_FRAME_HITCH_M848
            const T64VFrameTimesM848 times = {
                .frame_start = pacing_start,
                .music_start = pacing_before_music, .music_end = pacing_after_music,
                .present = report.present_times,
                .background_deliveries = report.background_deliveries,
#ifdef T64V_BACKGROUND_PROFILE_M867
                .background_decode_us = scene_decode_us,
#endif
            };
#ifdef T64V_BACKGROUND_SCHED_M899
            if(t64v_background_profile_sample_m900(&scene_background_profile,active,
                 &loop.background_schedule.frame,report.background_deliveries,scene_cache_hits)<0)
                scene_background_invalid=true;
#endif
#ifdef T64V_HEADROOM_M904
            if(t64v_headroom_stage_m904(&scene_headroom,active,
                active&&report.headroom_eligible,&times)<0)scene_headroom_invalid=true;
#ifdef T64V_RENDER_TIMING_M911
            if(t64v_render_profile_sample_m911(&scene_render_profile,active,
                active&&report.headroom_eligible,&report.render_sample,&report.present_times)<0)
                scene_render_invalid=true;
#endif
#endif
            if (
#ifdef T64V_BACKGROUND_PROFILE_M867
                (active && scene_decodes != report.background_deliveries) ||
#endif
                t64v_frame_hitches_sample_m848(&scene_frame_hitches, active ? &times : NULL) < 0) {
                (void)t64v_frame_hitches_sample_m848(&scene_frame_hitches, NULL);
                fprintf(stderr, "Frame hitch sample invalid\n");
            }
#endif
        }
#endif
#ifdef T64V_TV_AUDIO_CHECK
        /* Coalesce a frame's events and keep READY audible if it shares a frame. */
        cue = preferred_cue(report.audio_cues);
#endif
        if(save_interrupted)reset_frame_timing(&loop,sceKernelGetProcessTimeWide());
    }
done:
#ifdef T64V_LAUNCHER_MUSIC
#ifdef T64V_READY_SOURCE_EFFECTS_M842
    source_fx_cancel_m842();
#endif
    if (music_ready)
        finish_scene_music();
#ifdef T64V_READY_SOURCE_EFFECTS_M842
    /* Never invalidate waveform RAM while a failed/closing worker may
     * still be reading it. In that case keep static data until process
     * teardown rather than knowingly introducing an audio use-after-release. */
    if (!scene_music.stream)
        t64v_music_effect_sample_cache_release_m838();
#endif
#ifdef T64V_READY_SAMPLE_CACHE_M836
    t64v_music_sample_cache_release_m836();
#endif
#endif
#ifdef T64V_TV_AUDIO_CHECK
    close_audio_check(&audio_check);
#endif
#ifdef T64V_TV_TEST_M747
    /* A queued GPU draw may still reference the texture on an exit/error.
     * Wait before freeing loop textures in the separate QA build. */
    vita2d_wait_rendering_done();
#endif
#ifdef T64V_UPLOAD_MEASURE_M917
    /* No diagnostic disk traffic during play or PCM service. Save one
     * complete first SILENCE round only after normal exit and retirement. */
    if(!rc&&loop_ready&&!scene_music.stream&&loop.upload_measure_m917.state==M917_RETIRED){
        if(t64v_upload_save_m917(&loop.upload_measure_m917,"ux0:data/T64V/upload-measure-m917.csv"))
            fprintf(stderr,"Upload measurement save failed\n");
    }
#endif
    if(loop_ready)t64v_vita_cold_loop_close_m614(&loop);
    if(game_ready)t64v_vita_source_game_close_m667(&game);
    t64v_rom_close(&rom);vita2d_wait_rendering_done();
    if(startup_grid)vita2d_free_texture(startup_grid);
    if(grid_atlas){vita2d_free_texture(grid_atlas);grid_atlas=NULL;}
    if(ui_font_m1006){vita2d_free_texture(ui_font_m1006);ui_font_m1006=NULL;}
    if(ui_background_m1006){vita2d_free_texture(ui_background_m1006);ui_background_m1006=NULL;}
    (void)vita2d_fini();
#ifdef T64V_STARTUP_TIMING
    if (!rc && !score_recovery_shown && startup.presented && append_startup_timing(&startup) != 0)
        fprintf(stderr, "Startup timing report unavailable\n");
#endif
    sceKernelExitProcess(rc?1:0);return rc?1:0;
}
