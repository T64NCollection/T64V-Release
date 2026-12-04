#ifndef T64V_BOOT_TRANSITION_M594_INTERNAL_H
#define T64V_BOOT_TRANSITION_M594_INTERNAL_H

#include "t64v_boot_transition_m594.h"

typedef struct {
    T64VBootResourceGateM590 gate;
    uint32_t display_guest;
    unsigned next_tile;
} T64VBootRenderStepM860;

/* The caller keeps render state unchanged between preparation and commit.
 * Suppressed or invalid steps leave the plan untouched. */
int t64v_boot_render_prepare_step_m860(const T64VBootWorkerM580 *,
    const T64VBootRenderM593 *, T64VBootRenderStepM860 *);
void t64v_boot_render_commit_step_m860(T64VBootRenderM593 *,
    const T64VBootRenderStepM860 *, uint32_t *display_guest);

#endif
