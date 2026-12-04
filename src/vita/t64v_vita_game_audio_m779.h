#ifndef T64V_VITA_GAME_AUDIO_M779_H
#define T64V_VITA_GAME_AUDIO_M779_H

#include "../platform/t64v_cold_session_m613.h"

typedef enum {
    T64V_VITA_CUE_NONE = 0U,
    T64V_VITA_CUE_ROUND = 1U,
    T64V_VITA_CUE_LINE = 2U,
    T64V_VITA_CUE_GAME_OVER = 4U,
} T64VVitaCue;

typedef enum {
    T64V_VITA_AUDIO_IDLE,
    T64V_VITA_AUDIO_READY,
    T64V_VITA_AUDIO_PLAYING,
    T64V_VITA_AUDIO_GAME_OVER,
} T64VVitaAudioPhase;

typedef struct {
    T64VVitaAudioPhase phase;
    unsigned slots;
    int16_t lines[4];
} T64VVitaAudioSnapshot;

static inline T64VVitaAudioPhase t64v_vita_audio_phase(const T64VColdSessionM613 *session)
{
    if (session->state != T64V_COLD_LIVE_M613)
        return T64V_VITA_AUDIO_IDLE;
    if (session->frame.worker.stop_pc == 0x80015150U)
        return T64V_VITA_AUDIO_READY;
    if (session->frame.worker.stop_pc == 0x800151b0U &&
            t64v_read_be16(session->frame.setup.scene + 70) == 0)
        return T64V_VITA_AUDIO_PLAYING;
    const uint8_t *scene = session->frame.setup.scene;
    /* The shared result dispatch also handles objectives and multiplayer.
     * Only the single-player top-out result owns the Game Over cue. */
    if (session->frame.worker.stop_pc == 0x800153f4U &&
            t64v_read_be16(scene + 4) == 1 && t64v_read_be16(scene + 32) == 10)
        return T64V_VITA_AUDIO_GAME_OVER;
    return T64V_VITA_AUDIO_IDLE;
}

static inline unsigned t64v_vita_audio_allowed(const T64VColdSessionM613 *session)
{
    switch (t64v_vita_audio_phase(session)) {
    case T64V_VITA_AUDIO_PLAYING:
        return T64V_VITA_CUE_ROUND | T64V_VITA_CUE_LINE;
    case T64V_VITA_AUDIO_GAME_OVER:
        return T64V_VITA_CUE_GAME_OVER;
    default:
        return 0;
    }
}

static inline T64VVitaAudioSnapshot t64v_vita_audio_snapshot(const T64VColdSessionM613 *session)
{
    const T64VMultiFrameM505 *frame = &session->frame;
    T64VVitaAudioSnapshot snapshot = {.phase = t64v_vita_audio_phase(session)};
    if (snapshot.phase == T64V_VITA_AUDIO_PLAYING) {
        snapshot.slots = (unsigned)t64v_read_be16(frame->setup.scene + 64) & 15U;
        for (unsigned i = 0; i < 4; ++i) {
            if (snapshot.slots & (1U << i))
                snapshot.lines[i] = t64v_read_be16(frame->slot.boards[i] + 0x338);
        }
    }
    return snapshot;
}

/* Call after a successful update. Read only the committed owner state. */
static inline unsigned t64v_vita_audio_events(T64VVitaAudioSnapshot before,
                                              const T64VColdSessionM613 *session)
{
    const T64VVitaAudioSnapshot after = t64v_vita_audio_snapshot(session);
    if (after.phase == T64V_VITA_AUDIO_GAME_OVER && before.phase == T64V_VITA_AUDIO_PLAYING)
        return T64V_VITA_CUE_GAME_OVER;
    if (after.phase != T64V_VITA_AUDIO_PLAYING)
        return 0;
    if (before.phase == T64V_VITA_AUDIO_READY)
        return T64V_VITA_CUE_ROUND;
    if (before.slots == after.slots) {
        for (unsigned i = 0; i < 4; ++i) {
            if ((before.slots & (1U << i)) && after.lines[i] > before.lines[i])
                return T64V_VITA_CUE_LINE;
        }
    }
    return 0;
}

#endif
