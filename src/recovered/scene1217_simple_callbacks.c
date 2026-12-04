#include "scene1217_simple_callbacks.h"

int t64v_original_scene1217_simple_apply(
    T64VOriginalScene1217 *s,
    T64VOriginalScene1217Resources *r,
    int call) {
    int word_index;
    int16_t next,wait;
    if(!s || !r)return -1;
    switch(call) {
    case T64V_SCENE1217_INPUT_OR_ADVANCE:
        /* Original source 0x8001D0D4..0x8001D100.
         * Scene WAIT1800, DESIRED3, resource source
         * RAM0x80041D48; scene+0x0E=45 and +0x0C=0.
         * Last halfword store is the JR delay slot.
         */
        next=3;wait=1800;word_index=1;
        break;
    case T64V_SCENE1217_STATE12:
    case T64V_SCENE1217_STATE13:
    case T64V_SCENE1217_STATE14:
    case T64V_SCENE1217_STATE15:
    case T64V_SCENE1217_STATE16:
        /* Original raw12..16 helper source:
         * 0x8001D2E8, 0x8001D30C, 0x8001D330,
         * 0x8001D354, 0x8001D378.
         * Each waits 30, DESIRED is current raw index+1.
         */
        next=(int16_t)(call+11);
        wait=30;
        word_index=call;
        break;
    case T64V_SCENE1217_STATE17_COMPLETE:
        /* Original source 0x8001D08C..0x8001D0AC.
         * Wait180, DESIRED1, resource0x80041D40.
         * Final global SW occurs in JR delay slot.
         */
        next=1;wait=180;word_index=0;
        break;
    default:
        return -1; /* Original transition remains EXTERNAL. */
    }
    t64v_scene1217_put_s16(s,0x08,wait);
    t64v_scene1217_put_s16(s,0x18,next);
    r->output_resource=r->live_source_words[word_index];
    if(call==T64V_SCENE1217_INPUT_OR_ADVANCE) {
        t64v_scene1217_put_s16(s,0x0E,45);
        t64v_scene1217_put_s16(s,0x0C,0);
    }
    return 0;
}

void t64v_original_scene1217_simple_invoke(
    void *opaque,int call,T64VOriginalScene1217 *scene,
    T64VOriginalScene1217Args args) {
    T64VOriginalScene1217SimpleContext *ctx=
        (T64VOriginalScene1217SimpleContext *)opaque;
    if(!ctx)return;
    if(!scene || !ctx->resources) {
        ctx->error=-1;
        return;
    }
    if(call==T64V_SCENE1217_TRANSITION) {
        if(!ctx->transition_callback) {
            ctx->error=-1;
            return;
        }
        ++ctx->transition_call_count;
        ctx->transition_callback(
            ctx->transition_opaque,call,scene,args);
        return;
    }
    if(args.a0!=UINT32_C(0x800DEA20) ||
       t64v_original_scene1217_simple_apply(
           scene,ctx->resources,call)!=0) {
        ctx->error=-1;
        return;
    }
    ++ctx->simple_call_count;
}
