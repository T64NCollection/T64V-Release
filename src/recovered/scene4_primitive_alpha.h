#ifndef T64V_SCENE4_PRIMITIVE_ALPHA_H
#define T64V_SCENE4_PRIMITIVE_ALPHA_H

#include <stdint.h>

/* M198: observed original alternate display-builder SetPrimColor alpha.
 * This is a recovered command-parameter rule, not a pixel-blending model.
 * Nonzero scene values above 255 were not observed in the original trace. */
uint8_t t64v_scene4_primitive_alpha(uint16_t scene_halfword);

#endif
