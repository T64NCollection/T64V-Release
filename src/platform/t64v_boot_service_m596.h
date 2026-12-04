#ifndef T64V_BOOT_SERVICE_M596_H
#define T64V_BOOT_SERVICE_M596_H
#include "t64v_boot_raw_m587.h"
#include "../../romloader/t64v_boot_transition_m594.h"
/* Persistent owner of the original resource images and queued handle.
 * Heap allocate. Initial two slots correspond to M352 workspace
 * payload addresses. Caller selects actual render delivery boundary;
 * no original OS/VI scheduling rate is asserted. */
typedef struct {
    T64VBootRenderM593 render;
    uint32_t queued_resource,display_guest;
} T64VBootServiceM596;
typedef struct {
    uint32_t complete,payload,scratch;
} T64VBootDeliveryM596;
/* Service one game-worker tick. A submitted resource remains pending
 * until an explicit delivery is supplied on a later POLL. At EMPTY,
 * run the actual original pixel transition, including the 64th-step
 * completion. Only M592 resource handles supported. EVENT remains a
 * caller-owned service (NULL rejects a requested event).
 * All owned state and report roll back on failure. */
int t64v_boot_service_tick_m596(T64VRom *,T64VBootExchangeM585 *,
    T64VOriginalSceneNodeGraphInit *,T64VBootWorkerM580 *,
    T64VSessionInputClockM549 *,const T64VRawPad[4],uint32_t,
    T64VBootServiceM596 *,const T64VBootDeliveryM596 *,
    T64VBootWorkerHookM580,void *,T64VBootWorkerReportM580 *);
#endif
