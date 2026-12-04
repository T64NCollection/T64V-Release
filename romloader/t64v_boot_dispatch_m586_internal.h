#ifndef T64V_BOOT_DISPATCH_M586_INTERNAL_H
#define T64V_BOOT_DISPATCH_M586_INTERNAL_H
#include "t64v_boot_worker_m580.h"
/* Internal transaction-local boundary, before and after scene handler. */
typedef int (*T64VBootDispatchM586)(void *,T64VBootWorkerM580 *,int);
int t64v_rom_boot_dispatch_m586(T64VRom *,T64VBootWorkerM580 *,uint32_t,
    T64VBootWorkerHookM580,void *,T64VBootWorkerReportM580 *,T64VBootDispatchM586,void *);
typedef int (*T64VBootModeBodyM601)(void *,T64VBootWorkerM580 *);
int t64v_rom_boot_dispatch_m601(T64VRom *,T64VBootWorkerM580 *,uint32_t,
    T64VBootWorkerHookM580,void *,T64VBootWorkerReportM580 *,T64VBootDispatchM586,void *,
    T64VBootModeBodyM601,void *);
int t64v_rom_boot_resume_m712(T64VRom *,T64VBootWorkerM580 *,uint32_t,
    T64VBootWorkerHookM580,void *,T64VBootWorkerReportM580 *,T64VBootDispatchM586,void *,
    T64VBootModeBodyM601,void *);
#endif
