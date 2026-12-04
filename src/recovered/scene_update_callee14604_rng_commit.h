#ifndef T64V_ORIGINAL_UPDATE_14604_RNG_COMMIT_H
#define T64V_ORIGINAL_UPDATE_14604_RNG_COMMIT_H
#include "scene_update_callee14604_average_unequal.h"
#include <stdint.h>
/* M111 original owner N64 source 0x80014604 signed mode>=2,
 * average unequal branch into REAL nested original 0x80014740 JAL
 * to source original global RNG0x8000EF70, 93*u16>>16,
 * signed DIV31 quotient/HI, owner 3x4 pointer table and 32-word
 * list selection, original global0x800DD554 write, original RA/SP
 * return to UPDATE parent0x80015588. ROM tables caller-supplied. */
typedef struct {
    T64VOriginalUpdateCallee14604AverageUnequal unequal;
    uint8_t source_scene28_be2[2];
    uint32_t source_rng_seed32;
    uint32_t source_owner_table_ptrs12[12];
    uint32_t source_selected_table_words32[32];
    uint32_t source_global_800dd554;
    uint32_t source_stack_a1_after_rng;
    uint32_t source_rng_v0;
    uint32_t source_rng_quotient;
    uint32_t source_rng_remainder;
    uint32_t source_selected_a2;
    uint32_t source_return_v0;
    uint32_t source_return_ra;
    uint32_t source_return_sp;
    uint32_t source_stop_pc;
} T64VOriginalUpdateCallee14604RngCommit;
int t64v_original_update_callee14604_rng_commit(
    T64VOriginalUpdateCallee14604RngCommit *s);
#endif
