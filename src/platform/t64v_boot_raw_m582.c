#include "t64v_boot_raw_m582.h"
#include "../../romloader/t64v_board_buffers_internal.h"
#include <string.h>
typedef struct {
    T64VSessionInputClockM549 clock;
    T64VRawPad raw[4];
    T64VBootWorkerHookM580 service;
    void *context;
    unsigned polls;
} BootPoll;
static int service(void *ctx,enum T64VOriginalWorkerCallback kind,
    T64VBootWorkerM580 *state,uint32_t a,uint32_t b,uint32_t c)
{
    BootPoll *p=ctx;
    if(p->service(p->context,kind,state,a,b,c))return -1;
    if(kind==T64V_ORIGINAL_WORKER_POLL){
        uint8_t next[64];
        if(p->polls++||t64v_session_input_m549(&p->clock,state->pads,p->raw,next))return -1;
        memcpy(state->pads,next,64);
    }
    return 0;
}
int t64v_boot_raw_tick_m582(T64VRom *rom,T64VBootWorkerM580 *state,
    T64VSessionInputClockM549 *clock,const T64VRawPad raw[4],uint32_t sp,
    T64VBootWorkerHookM580 hook,void *ctx,T64VBootWorkerReportM580 *out)
{
    if(!rom||!hook)return -1;
    const T64VBoardBuffer r[]={{rom,sizeof(*rom)},{rom->cache,rom->cache_size},
        {state,sizeof(*state)},{clock,sizeof(*clock)},{raw,4*sizeof(*raw)},{out,sizeof(*out)}};
    if(!t64v_board_buffers_disjoint(r,sizeof(r)/sizeof(r[0]))||clock->initialized>1)return -1;
    BootPoll p={.clock=*clock,.service=hook,.context=ctx};
    memcpy(p.raw,raw,sizeof(p.raw));
    int rc=t64v_rom_boot_worker_m580(rom,state,sp,service,&p,out);
    if(!rc)*clock=p.clock;
    return rc;
}
