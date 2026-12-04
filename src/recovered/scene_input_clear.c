#include "scene_input_clear.h"
#include <string.h>

/* Original N64 helper source 0x8000E4DC..0x8000E550.
 * Original a1 is truncated to low two bits for player selector;
 * upper bits of a0 still affect original 16-bit mask semantics.
 * LW/SB original delays:
 * BEQZL at original 0x8000E530 conditionally executes its
 * LHU delay-slot only on the taken path. Both paths load LHU
 * of slot+0x0A before the eventual SH in JR delay slot.
 */
static void original_one_slot(uint8_t *p,uint32_t mask) {
    uint16_t old,new_mask;
    if((mask&1U)!=0U)p[12]=0x80U;
    if((mask&2U)!=0U)p[13]=0x80U;
    if((mask&4U)!=0U)p[14]=0x80U;
    if((mask&8U)!=0U)p[15]=0x80U;
    old=(uint16_t)(((uint16_t)p[10]<<8)|(uint16_t)p[11]);
    new_mask=(uint16_t)((~mask)<<8);
    old=(uint16_t)(old&new_mask);
    p[10]=(uint8_t)(old>>8);
    p[11]=(uint8_t)old;
}
int t64v_original_one_slot_input_clear(uint8_t slots[64], uint32_t mask, unsigned port) {
    if(!slots || port>3U)return -1;
    original_one_slot(slots+16U*port,mask);return 0;
}

int t64v_original_four_slot_input_clear(uint8_t slots[64],
                                        uint32_t mask) {
    unsigned i;
    if(!slots)return -1;
    /* Original 0x8000E554 explicitly JAL helper four
     * times with source a1=0,1,2,3 and unmodified a0. */
    for(i=0U;i<4U;i++)
        original_one_slot(slots+16U*i,mask);
    return 0;
}

void t64v_original_scene1217_complete_invoke(
    void *opaque,int original_call,
    T64VOriginalScene1217 *scene,
    T64VOriginalScene1217Args a) {
    T64VOriginalScene1217CompleteContext *ctx=
        (T64VOriginalScene1217CompleteContext *)opaque;
    uint8_t slots[64];
    if(!ctx)return;
    if(!scene || !ctx->resources ||
       !ctx->runtime_input_tail4) {
        ctx->error=-1;
        return;
    }
    if(original_call==T64V_SCENE1217_TRANSITION) {
        if(a.a0!=UINT32_C(15)) {
            ctx->error=-1;
            return;
        }
        memcpy(slots,scene->runtime_input,60U);
        memcpy(slots+60U,ctx->runtime_input_tail4,4U);
        if(t64v_original_four_slot_input_clear(
               slots,UINT32_C(15))!=0) {
            ctx->error=-1;
            return;
        }
        memcpy(scene->runtime_input,slots,60U);
        memcpy(ctx->runtime_input_tail4,slots+60U,4U);
        ++ctx->input_clear_calls;
        return;
    }
    if(a.a0!=UINT32_C(0x800DEA20) ||
       t64v_original_scene1217_simple_apply(
           scene,ctx->resources,original_call)!=0) {
        ctx->error=-1;
        return;
    }
    ++ctx->simple_calls;
}
