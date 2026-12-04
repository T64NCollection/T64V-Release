#ifndef T64V_BOOT_TICK_M586_H
#define T64V_BOOT_TICK_M586_H
#include "t64v_boot_exchange_m585.h"
/* Atomic original scene exchange + startup worker. External services
 * still own queue completion; audio explicitly disabled for this path; phase latch belongs to the consumer. */
int t64v_boot_tick_m586(T64VRom *,T64VBootExchangeM585 *,
    T64VOriginalSceneNodeGraphInit *,T64VBootWorkerM580 *,uint32_t,
    T64VBootWorkerHookM580,void *,T64VBootWorkerReportM580 *);
#endif
