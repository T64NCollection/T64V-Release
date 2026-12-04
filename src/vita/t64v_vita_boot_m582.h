#ifndef T64V_VITA_BOOT_M582_H
#define T64V_VITA_BOOT_M582_H
#include "../platform/t64v_boot_raw_m582.h"
/* Native local controller sample and bounded startup tick.
 * No graphics presentation or original OS queue emulation. */
int t64v_vita_boot_tick_m582(T64VRom *,T64VBootWorkerM580 *,
    T64VSessionInputClockM549 *,unsigned,uint32_t,T64VBootWorkerHookM580,
    void *,T64VBootWorkerReportM580 *);
#endif
