#ifndef T64V_COLD_LAUNCH_M670_H
#define T64V_COLD_LAUNCH_M670_H
#include "t64v_cold_graphics_m623.h"
/* Native developer startup policy for the recovered owner, not original
 * hardware initialization. The five samples are low 32 bits of caller's
 * clock returns (source 2A9E0 osGetTime-like service), in source call order.
 * Static gameplay RNG/title globals come from authenticated ROM. Native
 * descriptor and untouched allocator bytes are explicitly zeroed, palette
 * control starts at zero, audio is silent with four nodes. Owner has no
 * borrowed backing pointers. Optional existing save directory is read-only. */
int t64v_cold_launch_init_m670(T64VRom *,const uint32_t [5],const char *,T64VColdGraphicsM623 *);
#endif
