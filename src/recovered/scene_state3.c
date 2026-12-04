#include "scene_state3.h"

static int16_t sh16add(int16_t value,int32_t change) {
    return (int16_t)(uint16_t)(
        (uint32_t)(int32_t)value+(uint32_t)change);
}

int t64v_original_scene_state3(
    T64VOriginalSceneState3 *state,uint32_t source_input_flags,
    T64VOriginalScene3Invoke callback,void *opaque) {
    int calls=0;
    int16_t desired;
    int16_t remaining;
    if(!state || !callback)return -1;

    /* Original N64 0x8001F8EC immediately clears original
     * 0x800DEB68 EVEN on source skipped/busy paths.
     */
    state->phase_flag=0U;
    desired=state->desired;
    if(state->current!=desired) {
        if(state->output_pending!=0U)return 0;
        state->saved=state->current;
        state->transition=desired;
        callback(opaque,T64V_SCENE3_TRANSITION,state);
        /* Source 0x8001FA6C SB zero in the backwards
         * branch delay slot AFTER external transition call.
         */
        state->phase_flag=0U;
        return 1;
    }
    if(state->output_pending!=0U ||
       state->auxiliary_busy!=0U) {
        state->wait_counter=sh16add(state->wait_counter,1);
        return 0;
    }

    if((source_input_flags&UINT32_C(0x9000))!=0U) {
        callback(opaque,T64V_SCENE3_INPUT,state);
        calls++;
        /* Original source after callback reloads global
         * event0x800DEB98 and ORs bit0x20. Then reloads
         * source desired scene0x800DEA38.
         */
        state->global_event|=UINT32_C(0x20);
        desired=state->desired;
    } else if(state->wait_counter<0) {
        callback(opaque,T64V_SCENE3_NEGATIVE_WAIT,state);
        calls++;
        desired=state->desired;
    }

    /* Original signed LH period +0xEA2E -1 and SH16:
     * even -32768 wraps to +32767 before signed branch.
     */
    remaining=sh16add(state->phase_period,-1);
    state->phase_period=remaining;
    if(remaining<=0) {
        state->phase_counter=sh16add(state->phase_counter,1);
        state->phase_period=(
            ((uint16_t)state->phase_counter&1U)!=0U)?15:45;
    }
    state->phase_flag=(uint8_t)(
        (((uint16_t)state->phase_counter&1U)==0U)?1U:0U);

    /* Original 0x8001F9F8 tests cached desired after
     * possible callback, NOT an invented menu transition.
     * Original source triggers transition when desired==4.
     */
    if(desired==4) {
        state->saved=state->current;
        state->transition=desired;
        callback(opaque,T64V_SCENE3_TRANSITION,state);
        calls++;
    }
    return calls;
}
