#include "t64v_boot_service_m596.h"
#include "../../romloader/t64v_board_buffers_internal.h"
#include <stdlib.h>
typedef struct {
    T64VRom *rom;
    T64VBootServiceM596 *s;
    T64VBootDeliveryM596 d;
    T64VBootWorkerHookM580 event;
    void *ctx;
} Bridge;
static int service(void *ctx,enum T64VOriginalWorkerCallback kind,
    T64VBootWorkerM580 *w,uint32_t a,uint32_t b,uint32_t c)
{
    Bridge *p=ctx;T64VBootServiceM596 *s=p->s;
    if(kind==T64V_ORIGINAL_WORKER_POLL){
        if(!p->d.complete)return 0;
        if(!s->queued_resource||s->queued_resource!=w->globals.resource)return -1;
        int rc=t64v_boot_render_acquire_m593(p->rom,w,&s->render,p->d.payload,p->d.scratch);
        if(rc)return rc;
        s->queued_resource=0;return 0;
    }
    if(kind==T64V_ORIGINAL_WORKER_EVENT)
        return p->event?p->event(p->ctx,kind,w,a,b,c):-1;
    if(kind==T64V_ORIGINAL_WORKER_EMPTY){
        int rc=t64v_boot_render_step_m594(w,&s->render,&s->display_guest);
        return rc<0?rc:0;
    }
    if(kind==T64V_ORIGINAL_WORKER_SUBMIT){
        if(s->queued_resource||w->output_pending!=1||!w->globals.resource||w->auxiliary_busy)return -1;
        s->queued_resource=w->globals.resource;return 0;
    }
    return -1;
}
int t64v_boot_service_tick_m596(T64VRom *rom,T64VBootExchangeM585 *e,
    T64VOriginalSceneNodeGraphInit *g,T64VBootWorkerM580 *w,
    T64VSessionInputClockM549 *clock,const T64VRawPad raw[4],uint32_t sp,
    T64VBootServiceM596 *s,const T64VBootDeliveryM596 *d,
    T64VBootWorkerHookM580 event,void *ctx,T64VBootWorkerReportM580 *out)
{
    if(!rom)return -1;
    const T64VBoardBuffer r[]={{rom,sizeof(*rom)},{rom->cache,rom->cache_size},
        {e,sizeof(*e)},{g,sizeof(*g)},{w,sizeof(*w)},{clock,sizeof(*clock)},
        {raw,4*sizeof(*raw)},{s,sizeof(*s)},{d,sizeof(*d)},{out,sizeof(*out)}};
    if(!t64v_board_buffers_disjoint(r,10)||d->complete>1||
       (!d->complete&&(d->payload||d->scratch))||
       w->output_pending>1||!!s->queued_resource!=!!w->output_pending||
       (s->queued_resource&&s->queued_resource!=w->globals.resource)||
       s->render.transition.gate.busy!=w->auxiliary_busy)return -1;
    T64VBootServiceM596 *n=malloc(sizeof(*n));if(!n)return T64V_ROM_ERR_MEMORY;
    *n=*s;Bridge p={rom,n,*d,event,ctx};
    int rc=t64v_boot_raw_tick_m587(rom,e,g,w,clock,raw,sp,service,&p,out);
    if(!rc)*s=*n;
    free(n);return rc;
}
