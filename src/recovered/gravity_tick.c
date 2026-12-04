#include "gravity_tick.h"

static int16_t narrow(int32_t value) {
    /* Original MIPS SH preserves the bottom 16 bits. */
    return (int16_t)(uint16_t)(uint32_t)value;
}

void t64v_gravity_update(T64VGravityState *s, T64VCanMoveDown can_move,
                         void *context) {
    if (s->active==0) return;
    if ((s->buttons_or_flags & UINT16_C(0x0400))!=0)
        s->step_remaining=0;
    s->step_remaining=narrow((int32_t)s->step_remaining-1);
    if(s->step_remaining>0) return;
    /* Original MIPS JAL 0x80015CE0 with a1=board+0x350,
     * a2=0, a3=1; it determines whether one downward step fits.
     */
    if(can_move(context,s->shape_selector,0,1)!=0) {
        s->piece_y=narrow((int32_t)s->piece_y+1);
        s->step_remaining=s->step_interval;
        return;
    }
    if((s->buttons_or_flags & UINT16_C(0x0400))!=0)
        s->lock_remaining=narrow((int32_t)s->lock_remaining-1);
    s->lock_remaining=narrow((int32_t)s->lock_remaining-1);
    if(s->lock_remaining<=0)
        s->lock_state=1;
}
