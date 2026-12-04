#ifndef T64V_EFFECT_MENU_BOUNDARY_M958_H
#define T64V_EFFECT_MENU_BOUNDARY_M958_H
#include <stdint.h>
/* Source-only admission: snapshot the actual committed cold owner around
 * ONE successful tick. Dispatch/report fields must come from that tick.
 * Never call from the mutable staged callback or infer bits from input.
 * No playback, allocation, counter mutation or one-shot queue ownership.
 */
typedef struct {
    uint32_t before_state,after_state,before_pc,after_pc;
    uint32_t before_phase,after_phase,before_pause,after_pause;
    uint32_t before_current,after_current,before_history,after_history;
    int32_t dispatched_scene;
    uint32_t from_pc,next_pc,filtered_event,completed,muted;
} T64VEffectMenuBoundaryM958;
/* Output verified title bit5 and menu bits10/11 only. Settings bit14,
 * cancel bit6, transfers into board creation, and all other routes
 * deliberately withheld. Contradictory candidate reports and malformed
 * masks/flags/aliases reject atomically. A valid filtered zero stays zero.
 */
int t64v_effect_menu_boundary_m958(const T64VEffectMenuBoundaryM958 *,uint32_t *);
#endif
