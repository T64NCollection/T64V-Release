#ifndef T64V_VITA_MUSIC_FEED_H
#define T64V_VITA_MUSIC_FEED_H

#include "t64v_music_player.h"
#include "t64v_vita_pcm_producer.h"

typedef struct {
    T64VMusicPlayer *player;
    T64VVitaPcmProducer producer;
} T64VVitaMusicFeed;

/* Connect an initialized player and a started stream. Their lifetimes
 * must cover the feed. Use all three on the same producer thread. The
 * feed storage must be disjoint from the player and its borrowed inputs. */
int t64v_vita_music_feed_init(T64VVitaMusicFeed *feed, T64VMusicPlayer *player,
                            T64VVitaPcmStream *stream);

/* Render at most budget source frames, in batches, and feed the output
 * queue. A zero budget flushes pending output. Return 0, FULL for
 * backpressure, or a negative error. rendered_frames counts only new
 * source frames, even on error. It must be disjoint from the inputs.
 * A source failure is reported after the rendered prefix is submitted. */
int t64v_vita_music_feed_pump(T64VVitaMusicFeed *feed, size_t budget, size_t *rendered_frames);

/* Stop rendering and submit the buffered tail. Retry on FULL before
 * calling t64v_vita_pcm_stream_finish on the caller's stream handle.
 * A deferred source failure can be returned after the tail is submitted. */
int t64v_vita_music_feed_finish(T64VVitaMusicFeed *feed);

#endif
