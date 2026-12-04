#ifndef T64V_BOOT_RAW_M582_H
#define T64V_BOOT_RAW_M582_H
#include "../../romloader/t64v_boot_worker_m580.h"
#include "t64v_session_input_m549.h"
/* Real recovered input poll at the startup worker's external POLL
 * boundary. Queue/resource services remain explicit caller callbacks.
 * POLL service runs first (may latch a completed resource/scene);
 * then the raw sample updates the authoritative staged pad RAM.
 * No implicit pending clearing, phase promotion or timer decrement. */
int t64v_boot_raw_tick_m582(T64VRom *,T64VBootWorkerM580 *,
    T64VSessionInputClockM549 *,const T64VRawPad [4],uint32_t,
    T64VBootWorkerHookM580,void *,T64VBootWorkerReportM580 *);
#endif
