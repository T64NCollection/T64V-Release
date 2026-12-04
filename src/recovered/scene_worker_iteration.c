#include "scene_worker_iteration.h"
#include <stddef.h>
#include <stdint.h>

static int16_t be_signed16(const uint8_t *buf,size_t offset)
{
    uint32_t v=((uint32_t)buf[offset]<<8)|buf[offset+1U];
    return (int16_t)(v<32768U?(int32_t)v:(int32_t)v-65536);
}
static int poll_worker(T64VOriginalWorkerIteration *next,uint32_t guest_sp,
    T64VOriginalWorkerHook hook,void *context,uint32_t *mask)
{
    /* Original source starts at 0x80020534 after caller prologue; the
     * message-poll JAL delay slot loads a2=1. It may change live state. */
    if(hook(context,T64V_ORIGINAL_WORKER_POLL,next,
            UINT32_C(0x800C8230),guest_sp+108U,1U)!=0)return -1;
    /* Original source 0x80020544 reads live CURRENT only after POLL.
     * 20550 reads event 0x800469C4 only if signed current !=0. */
    if(be_signed16(next->live,0x14U)!=0 && next->event_word!=0U) {
        if(hook(context,T64V_ORIGINAL_WORKER_EVENT,next,0U,0U,0U)!=0)
            return -1;
        /* Original 0x80020564 clears event AFTER event callback. */
        next->event_word=0U;
        *mask|=1U;
    }
    return 0;
}
static int finish_worker(T64VOriginalWorkerIteration *next,uint32_t guest_sp,
    T64VOriginalWorkerHook hook,void *context,uint32_t *mask)
{
    /* Source 0x80020570 LH supplemental CURRENT EA66, BNEZL delay
     * slot may pre-read pending, but source 20584 always reloads it. */
    if(be_signed16(next->live,0x46U)==0) {
        if(hook(context,T64V_ORIGINAL_WORKER_EMPTY,next,0U,0U,0U)!=0)
            return -1;
        *mask|=2U;
    }
    if(next->pending==0U && next->busy==0U && next->tick_available!=0U) {
        /* Source 0x800205B0 JAL, original delay slot 205B4 sets
         * pending=1 BEFORE the external worker receives arguments. */
        next->pending=1U;
        if(hook(context,T64V_ORIGINAL_WORKER_SUBMIT,next,
                UINT32_C(0x800C8248),guest_sp+64U,1U)!=0)return -1;
        *mask|=4U;
    }
    /* Source 0x800205BC branch delay slot unconditionally marks token. */
    next->frame_token=1U;
    return 0;
}
int t64v_original_scene_worker_iteration(
    T64VOriginalWorkerIteration *state,
    uint32_t guest_sp,T64VOriginalWorkerHook hook,
    void *context,uint32_t *mask_out)
{
    T64VOriginalWorkerIteration next;
    uint32_t mask=0U;
    if(state==NULL || hook==NULL || mask_out==NULL ||
       (guest_sp&3U)!=0U || guest_sp>UINT32_MAX-112U)return -1;
    next=*state;
    if(poll_worker(&next,guest_sp,hook,context,&mask))return -1;
    if(hook(context,T64V_ORIGINAL_WORKER_DISPATCH,&next,0U,0U,0U)!=0)
        return -1;
    if(finish_worker(&next,guest_sp,hook,context,&mask))return -1;
    *state=next;
    *mask_out=mask;
    return 0;
}

/* The live adapter stops inside DISPATCH. Run its worker suffix and the
 * next iteration's poll before the next dispatcher consumes the graph. */
int t64v_worker_finish_and_poll_m712(T64VOriginalWorkerIteration *worker,uint32_t sp,
    T64VOriginalWorkerHook hook,void *ctx,uint32_t *mask)
{
    if(!worker||!hook||!mask||(sp&3U)||sp>UINT32_MAX-112U)return -1;
    T64VOriginalWorkerIteration next=*worker;
    uint32_t calls=0;
    if(finish_worker(&next,sp,hook,ctx,&calls)||poll_worker(&next,sp,hook,ctx,&calls))return -1;
    *worker=next;*mask=calls;return 0;
}
