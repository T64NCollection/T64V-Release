#ifndef T64V_VITA_MUSIC_SESSION_H
#define T64V_VITA_MUSIC_SESSION_H

#include "t64v_vita_music_feed.h"

typedef struct {
    T64VMusicSelection selection;
    T64VVitaMusicFeed feed;
    T64VVitaPcmStream *stream;
    unsigned track, tempo_us;
    unsigned queue_blocks, render_blocks;
    bool closing;
    bool mute_music; /* Set on the producer before servicing new PCM. */
} T64VVitaMusicSession;

/* Start with zeroed storage at a stable address. Use the session on
 * the producer thread. Keep the ROM and bank alive until finish.
 * Repeating a selection with the same track and tempo is a no-op.
 * Return FULL when a different track must wait for an unfinished
 * render block. Service the session and retry with the desired track.
 * A rejected or deferred selection leaves the active music intact. */
int t64v_vita_music_session_select(T64VVitaMusicSession *session, T64VRom *rom,
                                   const T64VMusicBank *bank, unsigned track, unsigned tempo_us);

enum { T64V_VITA_MUSIC_EFFECT_DEFERRED = 2 };

/* Start an indexed sound on the same player as the selected music.
 * Use a prepared effects bank, with level, pan and priority in 0–127.
 * Use the producer thread after a valid selection. The bank is
 * borrowed for this call. Return 1 for an accepted effect, 0 if no
 * sound or voice is available, or a negative error. DEFERRED means
 * a render block is unfinished. Service it and retry while eligible. */
int t64v_vita_music_session_play_effect(T64VVitaMusicSession *session, const T64VMusicBank *bank,
                                        unsigned effect, unsigned level, unsigned pan, unsigned priority);

/* Service once per launcher update. With a selection, open the worker
 * on demand and replenish the output queue toward queue_blocks (zero
 * selects three). Render at most render_blocks new blocks per call
 * (zero selects two). Both limits are bounded by the stream capacity.
 * Return zero, FULL for
 * backpressure, or a negative error. This never waits for the port.
 * After a worker failure, release it when it exits and retry startup
 * on a later service call. Playback state and unsubmitted PCM carry
 * over. Audio already handed to the failed worker can be lost.
 * Sample I/O retries preserve the unfinished block. A voice that
 * still fails after one effect retry or two music retries is dropped
 * so the other voices and later selections can continue. */
int t64v_vita_music_session_service(T64VVitaMusicSession *session);

/* Begin shutdown and retry on FULL to flush the rendered tail before
 * joining the worker. If the stream handle survives a cleanup error,
 * retry finish. Selection and service are closed after the first call. */
int t64v_vita_music_session_finish(T64VVitaMusicSession *session);

#endif
