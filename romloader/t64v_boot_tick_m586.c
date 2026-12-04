#include "t64v_boot_tick_m586.h"
#include "t64v_boot_tail_m588.h"
#include "t64v_boot_dispatch_m586_internal.h"
#include "t64v_board_buffers_internal.h"
#include <stdlib.h>
typedef struct {
    T64VRom *rom;
    T64VBootExchangeM585 exchange;
    T64VOriginalSceneNodeGraphInit graph;
} Stage;
static int boundary(void *ctx,T64VBootWorkerM580 *w,int after)
{
    Stage *s=ctx;
    if(!after)return t64v_boot_consume_m585(&s->exchange,&s->graph,w);
    int rc=t64v_boot_tail_m588(s->rom,w,s->exchange.previous_event);
    return rc?rc:t64v_boot_produce_m585(&s->exchange,&s->graph,w);
}
int t64v_boot_tick_m586(T64VRom *rom,T64VBootExchangeM585 *e,
    T64VOriginalSceneNodeGraphInit *g,T64VBootWorkerM580 *w,uint32_t sp,
    T64VBootWorkerHookM580 hook,void *ctx,T64VBootWorkerReportM580 *out)
{
    if(!rom||!hook)return -1;
    const T64VBoardBuffer r[]={{rom,sizeof(*rom)},{rom->cache,rom->cache_size},
        {e,sizeof(*e)},{g,sizeof(*g)},{w,sizeof(*w)},{out,sizeof(*out)}};
    if(!t64v_board_buffers_disjoint(r,6))return -1;
    Stage *s=malloc(sizeof(*s));if(!s)return T64V_ROM_ERR_MEMORY;
    s->rom=rom;s->exchange=*e;s->graph=*g;
    int rc=t64v_rom_boot_dispatch_m586(rom,w,sp,hook,ctx,out,boundary,s);
    if(!rc){*e=s->exchange;*g=s->graph;}
    free(s);return rc;
}
