/* Behavioral reconstruction from owner's Japanese Tetris 64 ROM.
 * ROM VRAM: 8000E298..8000E468. Input is osContGetReadData output,
 * supplied by caller; OS event transport is intentionally separate.
 *
 * Static interpretation verified by comparisons with MIPS instruction
 * execution in tools/verify_controller_state.py. No original ROM assets.
 */
#include "controller_state.h"
#include <stddef.h>

_Static_assert(sizeof(T64VRawPad)==6, "OSContPad-compatible input size");
_Static_assert(sizeof(T64VPadState)==16, "Recovered controller record size");

void t64v_update_controller_states(T64VPadState state[T64V_NUM_PADS],
                                  const T64VRawPad raw[T64V_NUM_PADS],
                                  uint32_t *poll_count, uint16_t *initialized) {
    unsigned i,bit;
    ++*poll_count; /* original 0x8004E46C increments even on first call */
    if(*initialized==0U) {
        *initialized=1U;
        return;
    }
    for(i=0;i<T64V_NUM_PADS;i++) {
        T64VPadState *s=&state[i];
        uint16_t button,pressed;
        if(raw[i].error!=0U) {
            s->connected=0;
            s->unused_2=0;
            s->buttons=0;
            s->just_pressed=0;
            s->previous=UINT16_C(0xFFFF);
            s->repeated=0;
            continue;
        }
        s->connected=1;
        button=raw[i].button;
        pressed=(uint16_t)((s->previous ^ button) & button);
        s->buttons=button;
        s->just_pressed=pressed;
        s->previous=button;
        s->repeated=0;
        /* The original code treats four bits in two pairs, not all
         * controller buttons. Timers are left intact on release or error.
         */
        for(bit=0;bit<4;bit++) {
            const uint16_t mask=(uint16_t)(1U<<(bit+8U));
            if((pressed&mask)!=0U) {
                s->repeated=(uint16_t)(s->repeated|mask);
                s->timers[bit]=30;
            } else if((button&mask)!=0U && (s->timers[bit]&0x80U)==0U) {
                s->timers[bit]=(uint8_t)(s->timers[bit]-1U);
                if(s->timers[bit]==0) {
                    s->repeated=(uint16_t)(s->repeated|mask);
                    s->timers[bit]=10;
                }
            }
        }
    }
}
