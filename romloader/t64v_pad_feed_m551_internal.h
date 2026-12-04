#ifndef T64V_PAD_FEED_M551_INTERNAL_H
#define T64V_PAD_FEED_M551_INTERNAL_H
#include <stdint.h>
#include <string.h>
/* Internal staged provider. Called at the existing original poll boundary:
 * after UPDATE input-inhibition writes, before next worker dispatch.
 * Exactly one invocation per full session tick; never install global hooks.
 * Callback context is transaction-local, discarded by caller on failure. */
typedef struct {
    int (*poll)(void *,const uint8_t [64],uint8_t [64]);
    void *context;
    unsigned used;
    /* Optional source worker suffix, after encode, before next input poll.
     * Only called by explicitly integrated paths; legacy NULL unchanged.
     * Context and globals must belong to the staged transaction. */
    int (*suffix)(void *,const uint8_t [360],uint32_t *,uint32_t *);
    /* M674: only the outer transaction owner can opt in. The frame is
     * disposable until that transaction commits, so inner supported
     * handlers need not allocate and copy another full frame. */
    unsigned disposable_frame;
    /* M715: optional last attempted Ready operation, outside committed state. */
    unsigned *ready_stage;
} T64VPadFeedM551;
static inline int t64v_pad_suffix_m611(T64VPadFeedM551 *feed,const uint8_t scene[360],
    uint32_t *seed,uint32_t *resource)
{
    return feed&&feed->suffix?feed->suffix(feed->context,scene,seed,resource):0;
}
static inline int t64v_pad_feed_m551(uint8_t current[64],
    const uint8_t fixed[64],T64VPadFeedM551 *feed)
{
    if(!feed){memcpy(current,fixed,64);return 0;}
    uint8_t next[64];
    if(feed->used || !feed->poll || feed->poll(feed->context,current,next))return -1;
    memcpy(current,next,64);feed->used=1;return 0;
}
#endif
