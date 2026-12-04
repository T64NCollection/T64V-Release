#ifndef T64V_VITA_PCM_PACING_H
#define T64V_VITA_PCM_PACING_H

#include "t64v_vita_pcm_stream.h"

typedef int (*T64VVitaPcmPump)(void *context, size_t budget);

/* Refill toward the requested block count (zero selects three blocks),
 * with up to render_blocks of new 48 kHz PCM per update (zero selects
 * two blocks). Both limits are bounded by the stream capacity. Pump with zero budget to flush any buffered prefix before
 * granting more rendering credit. Call on the stream's producer thread. */
int t64v_vita_pcm_refill(T64VVitaPcmStream *stream, unsigned queue_blocks, unsigned render_blocks,
                         T64VVitaPcmPump pump, void *context);

#endif
