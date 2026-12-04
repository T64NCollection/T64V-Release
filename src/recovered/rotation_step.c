#include "rotation_step.h"
#include "rotation_input.h"

static int16_t sh(int32_t v) {
    return (int16_t)(uint16_t)(uint32_t)v;
}

void t64v_rotation_update(T64VRotationStepState *s,
                          int use_boundary_only,
                          T64VRotationTry try_rotation,
                          T64VRotationAdjustY adjust_y,
                          void *context) {
    int32_t rotation,attempted=1;
    int32_t kick=0;
    if(s->active==0)return;
    s->phase_1=sh((int32_t)(uint16_t)s->phase_1*2);
    s->phase_2=sh((int32_t)(uint16_t)s->phase_2*2);
    rotation=t64v_rotation_input_delta(s->rotation_bits,
                                      s->reverse_rotation);
    while(rotation!=0) {
        const int32_t selector=(int32_t)s->logical_selector+rotation;
        int32_t delta;
        if(try_rotation(context,s,selector,use_boundary_only,&kick)!=0) {
            delta=(selector-(int32_t)s->display_selector)&7;
            s->piece_x=sh((int32_t)s->piece_x+kick);
            s->logical_selector=sh(selector);
            if(delta!=0) {
                if(rotation<0)delta-=8;
                s->pending_offset=sh(delta);
                s->global_event_bits|=1U;
            } else {
                s->pending_offset=0;
            }
            break;
        }
        if(!attempted || s->retry_enabled==0) break;
        attempted=0;
        if(rotation<0) {
            if(s->phase_2!=0) {
                rotation*=2;
                s->phase_2=0;
            } else {
                rotation=0;
                s->phase_2=1;
            }
        } else {
            if(s->phase_1!=0) {
                rotation*=2;
                s->phase_1=0;
            } else {
                rotation=0;
                s->phase_1=1;
            }
        }
    }
    if(use_boundary_only) adjust_y(context,s,2);
}
