#include "scene_states_0_2.h"

int t64v_original_scene_state_0_2(
    int source_scene_index,
    T64VOriginalSceneState012 *state,
    uint32_t original_inputs_flags,
    T64VOriginalScene012Invoke callback,void *opaque) {
    int original_cb;
    if(!state || !callback ||
       source_scene_index<0 || source_scene_index>2)return -1;

    /* Source state0 0x8001F72C:
     * If original current matches desired, always
     * call original 0x8001D08C. Else do transition
     * only when source pending message flag is zero.
     */
    if(source_scene_index==0) {
        if(state->scene_current==state->scene_desired) {
            callback(opaque,T64V_SCENE_0_ACTIVE,state);
            return 1;
        }
    } else if(state->scene_current==state->scene_desired) {
        /* Source states1/2 0x8001F790 / 0x8001F838:
         * if busy, increment signed original wait_counter
         * with SH16 low-halfword wrap and return.
         * Otherwise require signed counter negative OR
         * original combined source flag bits 0xD000.
         */
        if(state->auxiliary_busy!=0U) {
            state->wait_counter=(int16_t)(
                (uint16_t)((uint32_t)(int32_t)state->wait_counter+1U));
            return 0;
        }
        if(state->wait_counter>=0 &&
           (original_inputs_flags&UINT32_C(0xD000))==0U)
            return 0;
        original_cb=(source_scene_index==1)
            ?T64V_SCENE_1_START:T64V_SCENE_2_START;
        callback(opaque,original_cb,state);
        return 1;
    }

    /* Source unequal current/desired for states0,1,2:
     * no callback or writes when original outgoing
     * message flag is nonzero. Otherwise save current
     * into +0xEA3A, desired into +0xEA36, and invoke
     * original 0x8000E554 with literal a0=15.
     */
    if(state->output_pending!=0U)return 0;
    state->scene_saved=state->scene_current;
    state->scene_transition=state->scene_desired;
    callback(opaque,T64V_SCENE_TRANSITION,state);
    return 1;
}
