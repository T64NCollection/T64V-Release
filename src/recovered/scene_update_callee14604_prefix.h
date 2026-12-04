#ifndef T64V_ORIGINAL_UPDATE_CALLEE14604_PREFIX_H
#define T64V_ORIGINAL_UPDATE_CALLEE14604_PREFIX_H
#include <stdint.h>
/* First bounded original owner N64 ROM 0x80014604 source branch.
 * Actual parent UPDATE JAL source0x80015580 -> 0x80014604.
 * For signed scene mode+4 <2, execute real original nested
 * 0x80014624 JAL0x8001445C selector, stop at original0x8001462C;
 * else skip helper, stop at source0x8001463C. Never claim later
 * 119-word callee or next RNG JAL is implemented. */
typedef struct {
    uint8_t source_scene_mode4_be2[2];
    uint8_t source_selector_800dea60_be2[2];
    uint32_t source_live_player_pointers4[4];
    uint32_t source_scene_a0_address;
    uint32_t source_stack_entry;
    uint32_t source_incoming_ra;
    uint32_t source_stack_arg0_before;
    uint32_t source_stack_arg0_after;
    uint32_t source_saved_ra;
    uint32_t source_current_ra;
    uint32_t source_return_v0;
    uint32_t source_next_pc;
    uint32_t source_nested_selector_calls;
} T64VOriginalUpdateCallee14604Prefix;
int t64v_original_update_callee14604_prefix(
    T64VOriginalUpdateCallee14604Prefix *s);
#endif
