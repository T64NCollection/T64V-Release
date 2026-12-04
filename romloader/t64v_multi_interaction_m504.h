#ifndef T64V_MULTI_INTERACTION_M504_H
#define T64V_MULTI_INTERACTION_M504_H
#include "t64v_active_sweep_m496.h"
/* Actual incoming stack words read at 14CF0..14CF8, and
 * written back at 15008..15010. Guest pointer, not host pointer.
 * Supply live values; unsuccessful selection does not dereference V1. */
typedef struct {
    uint32_t a0,t4,v1;
} T64VMultiScratchM504;
typedef struct {
    uint32_t stop_pc,branch,call_a0,call_ra,call_sp;
    uint32_t transfers,cycles,blocked;
} T64VMultiInteractionM504;
int t64v_original_multi_interaction_m504(
    T64VOriginalSetupStateM468 *setup,T64VOriginalUpdateHandlerEntry *entry,
    T64VBoardCreateSlotM472 *slot,const T64VActiveSweepM496 *sweep,
    T64VMultiScratchM504 *scratch,T64VMultiInteractionM504 *out);
#endif
