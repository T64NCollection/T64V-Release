#ifndef T64V_VITA_BOOT_M587_H
#define T64V_VITA_BOOT_M587_H
#include "../platform/t64v_boot_raw_m587.h"
int t64v_vita_boot_tick_m587(T64VRom *,T64VBootExchangeM585 *,
    T64VOriginalSceneNodeGraphInit *,T64VBootWorkerM580 *,
    T64VSessionInputClockM549 *,unsigned,uint32_t,T64VBootWorkerHookM580,
    void *,T64VBootWorkerReportM580 *);
#endif
