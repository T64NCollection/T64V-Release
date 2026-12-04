#ifndef T64V_BOOT_RENDER_M599_H
#define T64V_BOOT_RENDER_M599_H
#include "t64v_boot_render_m593.h"
/* Actual render acquisition extended to the 93 title-confirm resources.
 * Shares the M593 transactional buffer/seed/ack path. */
int t64v_boot_render_acquire_m599(T64VRom *,T64VBootWorkerM580 *,
    T64VBootRenderM593 *,uint32_t new_payload,uint32_t new_scratch);
#endif
