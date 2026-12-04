#ifndef T64V_BOOT_MODE_M601_H
#define T64V_BOOT_MODE_M601_H
#include "t64v_boot_service_m596.h"
/* Persistent palette preparation state and explicit graphics counter.
 * The caller supplies source masks and control from initialized RAM. */
typedef struct {
    uint8_t prepare_masks[8],prepare_output[256];
    uint32_t prepare_control;
} T64VBootModePaletteM601;
/* Extended cold startup tick through phase4 main mode. Actual resource
 * delivery chooses large or small image decoder; phase4 uses M562 and
 * real transition counter. Silent audio path with engine status zero.
 * Category confirmation queues 6/8/10; subsequent dispatch is still a
 * boundary. B/title/option/timeout remain outside this bounded path.
 * All caller-owned state is staged and commits together. */
int t64v_boot_mode_tick_m601(T64VRom *,T64VBootExchangeM585 *,
    T64VOriginalSceneNodeGraphInit *,T64VBootWorkerM580 *,
    T64VSessionInputClockM549 *,const T64VRawPad[4],uint32_t,
    T64VBootServiceM596 *,const T64VBootDeliveryM596 *,T64VBootModePaletteM601 *,
    T64VBootWorkerHookM580,void *,T64VBootWorkerReportM580 *);
#endif
