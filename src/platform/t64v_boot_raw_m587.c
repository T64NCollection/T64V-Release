#include "t64v_boot_raw_m587.h"
#include "../../romloader/t64v_board_buffers_internal.h"
#include <string.h>
typedef struct {
    T64VSessionInputClockM549 clock;
    T64VRawPad raw[4];
    T64VBootWorkerHookM580 hook;
    void *ctx;
    unsigned polled;
} Poll;
static int service(void *ctx,enum T64VOriginalWorkerCallback kind,
    T64VBootWorkerM580 *w,uint32_t a,uint32_t b,uint32_t c)
{
    Poll *p=ctx;
    if(p->hook(p->ctx,kind,w,a,b,c))return -1;
    if(kind==T64V_ORIGINAL_WORKER_POLL){
        uint8_t next[64];
        if(p->polled++||t64v_session_input_m549(&p->clock,w->pads,p->raw,next))return -1;
        memcpy(w->pads,next,sizeof(next));
    }
    return 0;
}
int t64v_boot_raw_tick_m587(T64VRom *rom,T64VBootExchangeM585 *e,
    T64VOriginalSceneNodeGraphInit *g,T64VBootWorkerM580 *w,
    T64VSessionInputClockM549 *clock,const T64VRawPad raw[4],uint32_t sp,
    T64VBootWorkerHookM580 hook,void *ctx,T64VBootWorkerReportM580 *out)
{
    if(!rom||!hook)return -1;
    const T64VBoardBuffer r[]={{rom,sizeof(*rom)},{rom->cache,rom->cache_size},
        {e,sizeof(*e)},{g,sizeof(*g)},{w,sizeof(*w)},{clock,sizeof(*clock)},
        {raw,4*sizeof(*raw)},{out,sizeof(*out)}};
    if(!t64v_board_buffers_disjoint(r,8)||clock->initialized>1)return -1;
    Poll p={.clock=*clock,.hook=hook,.ctx=ctx};
    memcpy(p.raw,raw,sizeof(p.raw));
    int rc=t64v_boot_tick_m586(rom,e,g,w,sp,service,&p,out);
    if(!rc)*clock=p.clock;
    return rc;
}
