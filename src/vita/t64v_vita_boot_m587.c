#include "t64v_vita_boot_m587.h"
#include "t64v_vita_session_pads_m553.h"
int t64v_vita_boot_tick_m587(T64VRom *rom,T64VBootExchangeM585 *e,
    T64VOriginalSceneNodeGraphInit *g,T64VBootWorkerM580 *w,
    T64VSessionInputClockM549 *clock,unsigned slot,uint32_t sp,
    T64VBootWorkerHookM580 hook,void *ctx,T64VBootWorkerReportM580 *out)
{
    if(!rom||!e||!g||!w||!clock||!hook||!out||slot>=4)return -1;
    T64VRawPad raw[4];
    if(t64v_vita_session_poll_local_m553(slot,raw))return -1;
    return t64v_boot_raw_tick_m587(rom,e,g,w,clock,raw,sp,hook,ctx,out);
}
