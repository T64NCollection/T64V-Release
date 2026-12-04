#ifndef T64V_BOOT_RAW_M587_H
#define T64V_BOOT_RAW_M587_H
#include "../../romloader/t64v_boot_tick_m586.h"
#include "t64v_session_input_m549.h"
/* Combined input, original consumer/handler/producer and outer worker
 * transaction. Explicit service callbacks still own resource completion. */
int t64v_boot_raw_tick_m587(T64VRom *,T64VBootExchangeM585 *,
    T64VOriginalSceneNodeGraphInit *,T64VBootWorkerM580 *,
    T64VSessionInputClockM549 *,const T64VRawPad [4],uint32_t,
    T64VBootWorkerHookM580,void *,T64VBootWorkerReportM580 *);
#endif
