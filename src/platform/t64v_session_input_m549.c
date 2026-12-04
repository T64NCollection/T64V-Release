#include "t64v_session_input_m549.h"
#include "../../romloader/t64v_board_buffers_internal.h"
#include <string.h>
static uint16_t get16(const uint8_t *p)
{
    return (uint16_t)(((uint16_t)p[0]<<8)|p[1]);
}
static void put16(uint8_t *p,uint16_t v)
{
    p[0]=(uint8_t)(v>>8);p[1]=(uint8_t)v;
}
int t64v_session_input_m549(T64VSessionInputClockM549 *clock,
    const uint8_t current[64],const T64VRawPad raw[4],uint8_t next[64])
{
    const T64VBoardBuffer regions[]={{clock,sizeof(*clock)},{current,64},
        {raw,4*sizeof(*raw)},{next,64}};
    if(!t64v_board_buffers_disjoint(regions,sizeof(regions)/sizeof(regions[0])) ||
       clock->initialized>1)return -1;
    T64VPadState state[4]={{0}};
    uint8_t output[64];
    T64VSessionInputClockM549 c=*clock;
    for(unsigned i=0;i<4;i++){
        const uint8_t *p=current+16*i;T64VPadState *s=state+i;
        s->connected=get16(p);s->unused_2=p[2];s->unused_3=p[3];
        s->buttons=get16(p+4);s->just_pressed=get16(p+6);
        s->previous=get16(p+8);s->repeated=get16(p+10);
        memcpy(s->timers,p+12,4);
    }
    t64v_update_controller_states(state,raw,&c.poll_count,&c.initialized);
    for(unsigned i=0;i<4;i++){
        uint8_t *p=output+16*i;const T64VPadState *s=state+i;
        put16(p,s->connected);p[2]=s->unused_2;p[3]=s->unused_3;
        put16(p+4,s->buttons);put16(p+6,s->just_pressed);
        put16(p+8,s->previous);put16(p+10,s->repeated);
        memcpy(p+12,s->timers,4);
    }
    *clock=c;memcpy(next,output,64);
    return 0;
}
