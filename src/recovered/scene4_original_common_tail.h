#ifndef T64V_SCENE4_ORIGINAL_COMMON_TAIL_H
#define T64V_SCENE4_ORIGINAL_COMMON_TAIL_H
#include <stdint.h>
/* Original scene4 common-tail helper 0x8001D39C..0x8001D478,
 * POST external 0x80022214 resource lookup only. Caller provides lookup's
 * two 32-bit outputs (stack+20,stack+24), plus original a3 flags.
 * No source ROM access, scene readiness, renderer, or device effects.
 * This is not the full original scene4 common tail. */
typedef struct {
    int16_t f0,f2,f4,f6,f8,f10,f12;
    uint8_t f22,f23,f24;
} T64VScene4CommonTail;
int t64v_original_scene4_common_tail_postlookup(T64VScene4CommonTail *state,
    uint32_t lookup20,uint32_t lookup24,uint32_t flags);
#endif
