#ifndef T64V_BOOT_RESOURCE_GATE_M590_H
#define T64V_BOOT_RESOURCE_GATE_M590_H
#include "t64v_boot_worker_m580.h"
/* Source render-worker completion (1295C JAL delay + 12840 leaf).
 * Invoke ONLY after actual external transition preparation succeeds.
 * No automatic acknowledgement or resource load is performed here. */
int t64v_boot_resource_ack_m590(T64VBootWorkerM580 *);
/* Original transition progress globals 80042EE4..80042EF0.
 * Model only the source counter/free suffix 12594..125E8 after
 * a successful visual transition step; not the visual renderer. */
typedef struct {
    uint32_t counter,busy,previous,scratch;
} T64VBootResourceGateM590;
typedef int (*T64VBootResourceFreeM590)(void *,uint32_t,uint32_t);
int t64v_boot_resource_advance_m590(T64VBootResourceGateM590 *,
    T64VBootResourceFreeM590,void *);
#endif
