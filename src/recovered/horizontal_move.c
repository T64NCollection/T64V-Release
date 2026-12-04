#include "horizontal_move.h"

static int16_t halfword(int32_t v) {
    return (int16_t)(uint16_t)(uint32_t)v;
}

void t64v_horizontal_move(T64VHorizontalMoveState *s,
                          T64VHorizontalCollision can_place,
                          void *ctx) {
    int action=0;
    if(s->active!=0) {
        if((s->input_bits & 0x0200U)!=0U) {
            action=1;
            if(s->last_direction>=0) {
                s->repeat_countdown=15;
                action=3;
            } else if(s->repeat_countdown<0) {
                s->repeat_countdown=0;
            }
            s->last_direction=-1;
        } else if((s->input_bits & 0x0100U)!=0U) {
            action=1;
            if(s->last_direction<=0) {
                s->repeat_countdown=15;
                action=3;
            } else if(s->repeat_countdown<0) {
                s->repeat_countdown=0;
            }
            s->last_direction=1;
        } else {
            s->last_direction=0;
        }
    }
    if(action==0) return;
    if((action&2)==0) {
        s->repeat_countdown=halfword((int32_t)s->repeat_countdown-1);
        if(s->repeat_countdown>0) return;
    }
    if(!can_place(ctx,s,s->selector,s->last_direction,0)) return;
    s->rotation_wait_1=0;
    s->rotation_wait_2=0;
    s->piece_x=halfword((int32_t)s->piece_x+s->last_direction);
    if(!can_place(ctx,s,s->selector,s->last_direction,0))
        s->global_event_bits|=2U;
}
