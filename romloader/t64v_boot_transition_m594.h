#ifndef T64V_BOOT_TRANSITION_M594_H
#define T64V_BOOT_TRANSITION_M594_H
#include "t64v_boot_render_m593.h"
/* Source 1130C and 116D8..125E8, all sixteen modes; unsupported indices
 * deliberately rejected. Returns 0 for a visual step, 1 if original
 * pending/idle gate suppresses the step, negative for unsupported
 * state. Display guest identifies the selected original pixel buffer,
 * not an emitted RDP command. Terminal step logically releases scratch. */
int t64v_boot_render_step_m594(T64VBootWorkerM580 *,T64VBootRenderM593 *,
    uint32_t *display_guest);
#endif
