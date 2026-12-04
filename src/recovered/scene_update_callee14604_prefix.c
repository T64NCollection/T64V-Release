#include "scene_update_callee14604_prefix.h"
#include "scene_update_player_selector.h"
#include <stdint.h>
static int16_t n64_s16(const uint8_t *v) {
    return (int16_t)(uint16_t)(((uint16_t)v[0]<<8)|v[1]);
}
int t64v_original_update_callee14604_prefix(
        T64VOriginalUpdateCallee14604Prefix *s) {
    T64VOriginalUpdateCallee14604Prefix n;
    T64VOriginalUpdatePlayerSelector selector;
    unsigned i;
    if(!s || s->source_stack_entry<24U ||
       (s->source_stack_entry&3U)!=0U ||
       (s->source_scene_a0_address&3U)!=0U)return -1;
    n=*s;
    /* Original source 0x80014604 -24 stack, 0x14608 save RA+20. */
    n.source_saved_ra=n.source_incoming_ra;
    n.source_stack_arg0_after=n.source_stack_arg0_before;
    n.source_nested_selector_calls=0U;
    if(n64_s16(n.source_scene_mode4_be2)<2) {
        /* Original source JAL at0x80014624 and its SHARED live
         * N64 selector 0x8001445C with original 0x80014628
         * SW a0,+24(sp) in the JAL delay slot. */
        selector.source_selector_be2[0]=n.source_selector_800dea60_be2[0];
        selector.source_selector_be2[1]=n.source_selector_800dea60_be2[1];
        for(i=0U;i<4U;i++)selector.source_player_pointer_words4[i]=
            n.source_live_player_pointers4[i];
        selector.source_return_v0=0U;
        if(t64v_original_update_player_selector(&selector)!=0)return -1;
        n.source_stack_arg0_after=n.source_scene_a0_address;
        n.source_return_v0=selector.source_return_v0;
        n.source_current_ra=UINT32_C(0x8001462C);
        n.source_next_pc=UINT32_C(0x8001462C);
        n.source_nested_selector_calls=1U;
    } else {
        /* Original source 0x80014614 LUI v0,0x800E;
         * signed mode+4 SLTI<2 then 0x8001461C BEQZ taken.
         * Source 0x80014620 LUI t8 executes in its delay. */
        n.source_return_v0=UINT32_C(0x800E0000);
        n.source_current_ra=n.source_incoming_ra;
        n.source_next_pc=UINT32_C(0x8001463C);
    }
    *s=n;
    return 0;
}
