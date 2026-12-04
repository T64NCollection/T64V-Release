#include "t64v_vita_session_pads_m553.h"
#include "../../romloader/t64v_board_buffers_internal.h"
#include <string.h>
#include <stdbool.h>
int t64v_vita_session_map_m553(const SceCtrlData pads[4],
    const uint8_t valid[4],T64VRawPad out[4])
{
    const T64VBoardBuffer regions[]={{pads,4*sizeof(*pads)},
        {valid,4},{out,4*sizeof(*out)}};
    if(!t64v_board_buffers_disjoint(regions,sizeof(regions)/sizeof(regions[0])))return -1;
    T64VRawPad next[4]={{0}};
    for(unsigned i=0;i<4;i++){
        uint32_t b=pads[i].buttons;
        if(valid[i]>1 || (!valid[i] && b))return -1;
        next[i].error=valid[i]?0:1;
        if(!valid[i])continue;
        if(b&SCE_CTRL_UP)next[i].button|=0x0800U;
        if(b&SCE_CTRL_DOWN)next[i].button|=0x0400U;
        if(b&SCE_CTRL_LEFT)next[i].button|=0x0200U;
        if(b&SCE_CTRL_RIGHT)next[i].button|=0x0100U;
        if(b&SCE_CTRL_CIRCLE)next[i].button|=0x8000U;
        if(b&(SCE_CTRL_CROSS|SCE_CTRL_SQUARE))next[i].button|=0x4000U;
        if(b&SCE_CTRL_START)next[i].button|=0x1000U;
    }
    memcpy(out,next,sizeof(next));return 0;
}
int t64v_vita_session_poll_local_m553(unsigned slot,T64VRawPad out[4])
{
    if(slot>=4 || !out)return -1;
    SceCtrlData pads[4]={{0}};uint8_t valid[4]={0};
    if(sceCtrlPeekBufferPositive(0,&pads[slot],1)!=1)return -1;
    valid[slot]=1;
    return t64v_vita_session_map_m553(pads,valid,out);
}

#ifdef T64V_ATTACK_CONTROLS_M963
int t64v_vita_session_map_attack_m963(T64VVitaAttackControlsM963 *controls,
    const SceCtrlData pads[4],const uint8_t valid[4],unsigned eligible,T64VRawPad out[4])
{
    enum { CYCLE_TARGET = 0x10U, SEND_ATTACK = 0x20U };
    const T64VBoardBuffer regions[]={{pads,4*sizeof(*pads)}, {valid,4},
        {out,4*sizeof(*out)}, {controls,sizeof(*controls)}};
    if((eligible&~15U)||!t64v_board_buffers_disjoint(regions,4))return -1;
    if(t64v_vita_session_map_m553(pads,valid,out))return -1;

    for(unsigned i=0;i<4;++i){
        if(!valid[i]){
            /* A newly connected pad must show that the button is up. */
            controls->blocked[i]=CYCLE_TARGET|SEND_ATTACK;
            continue;
        }

        const uint32_t b=pads[i].buttons;
        const bool left=(b&(SCE_CTRL_LTRIGGER|SCE_CTRL_L1))!=0;
        const bool right=(b&(SCE_CTRL_RTRIGGER|SCE_CTRL_R1))!=0;
        const bool cycle=(b&SCE_CTRL_TRIANGLE)!=0;
        const unsigned held=(cycle?CYCLE_TARGET:0U)|(right?SEND_ATTACK:0U);

        controls->blocked[i]&=held;
        if(!(eligible&(1U<<i))||(b&(SCE_CTRL_SELECT|SCE_CTRL_START))||
            (left&&right)||(cycle&&right))
            controls->blocked[i]|=held;
        out[i].button|=held&~controls->blocked[i];
    }
    return 0;
}
#endif
