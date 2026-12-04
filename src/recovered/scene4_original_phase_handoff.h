#ifndef T64V_SCENE4_ORIGINAL_PHASE_HANDOFF_H
#define T64V_SCENE4_ORIGINAL_PHASE_HANDOFF_H
#include <stdint.h>
/* Small, original-source 0x8001FB78..0x8001FBA8 phase mismatch gate
 * and 0x8001F5D8..0x8001F62C phase snapshot/latch. Source scene RAM
 * root 0x800DEA20 field offsets are critical:
 * +18 prior active; +20 active; +22 queued; +24 requested;
 * +26 prior active at request time; +68 prior submode; +70 submode.
 * M294 menu actions set +24, NOT +20. The original mismatch handler
 * writes +22 from requested+24, then a later separate snapshot path
 * publishes +22 into +20. These APIs are deliberately separate.
 * Original external 0x8000E554(15) is modeled by a caller callback;
 * its actual original side effects/transition scheduling are NOT
 * reproduced here. Strict native failures leave caller state intact.
 */
typedef struct {
    int16_t previous_field18;
    int16_t active_field20;
    int16_t queued_field22;
    int16_t requested_field24;
    int16_t previous_request_field26;
    int16_t submode_field68;
    int16_t submode_field70;
} T64VOriginalScene4PhaseHandoff;
typedef int (*T64VOriginalScene4PhaseNotify)(void *opaque,
    uint32_t original_argument);
/* Called on original source PC0x8001FB78 branch only. If active==
 * requested, no state write and no callback, returns0 with changed0.
 * On mismatch stage queued and prior request, notify 15, changed1.
 * Source writes queued during JAL delay slot, before the callback.
 * Native exposes staged fields to callback and restores the prior state
 * on synthetic failure. Callback must not mutate state or alias out. */
int t64v_original_scene4_phase_request(
    T64VOriginalScene4PhaseHandoff *state,
    T64VOriginalScene4PhaseNotify notify,void *context,int *changed);
/* Separate snapshot source PC0x8001F5D8: previous18=active20,
 * active20=queued22; submode68=submode70; if new active is NOT 5/7/9
 * both source submode fields68/70 reset to zero. Original code may
 * do other graphics/scene setup outside this local bounded span. */
int t64v_original_scene4_phase_latch(
    T64VOriginalScene4PhaseHandoff *state);
#endif
