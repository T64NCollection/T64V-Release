#ifndef T64V_SCENE4_ORIGINAL_PHASE_BRIDGE_H
#define T64V_SCENE4_ORIGINAL_PHASE_BRIDGE_H
#include <stdint.h>
/* Owner-ROM N64 original 0x8001D25C..0x8001D2C0.
 * Reads signed halfword scene+20 (NOT scene+24 written by the M294
 * menu-choice action setter!). When scene+20 is 6/8/10, the source
 * invokes a distinct helper at 0x8001D220/234/248 to set scene+24
 * to 5/7/9 respectively and to clear scene+28/+30. Other values
 * preserve those fields. How/when scene+20 receives 6/8/10 is an
 * INDEPENDENT dependency not yet recovered. No game launch logic. */
typedef struct {
 int16_t source_field20;
 int16_t destination_field24;
 int16_t field28;
 int16_t field30;
} T64VOriginalScene4PhaseBridge;
int t64v_original_scene4_phase_bridge(T64VOriginalScene4PhaseBridge *s);
#endif
