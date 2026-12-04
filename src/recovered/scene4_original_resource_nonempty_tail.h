#ifndef T64V_SCENE4_ORIGINAL_RESOURCE_NONEMPTY_TAIL_H
#define T64V_SCENE4_ORIGINAL_RESOURCE_NONEMPTY_TAIL_H
#include <stdint.h>
/* Source leaf 0x8001CA04..0x8001CA24 after nonempty arithmetic.
 * Accumulated base and adjustment are source s0 and v1-derived t7;
 * original caller passes the third arg unchanged. The fourth arg is not
 * used by this tail; stack +0x34 is the second output POINTER. */
typedef struct {uint32_t word0,word1;} T64VOriginalResourceNonemptyTail;
int t64v_original_scene4_resource_nonempty_tail(uint32_t base,
    uint32_t adjustment,uint32_t third_argument,
    T64VOriginalResourceNonemptyTail *result);
#endif
