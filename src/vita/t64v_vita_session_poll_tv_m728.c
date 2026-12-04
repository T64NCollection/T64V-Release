#include "t64v_vita_session_poll_tv_m728.h"
#include <string.h>
#ifdef T64V_ATTACK_CONTROLS_M963
#include "../../romloader/t64v_board_buffers_internal.h"
#endif

static int sample_tv(SceCtrlData pads[4],uint8_t valid[4])
{
    SceCtrlPortInfo info={0};
    int rc=sceCtrlGetControllerPortInfo(&info);
    if(rc)return rc<0?rc:-1;
    for(unsigned i=0;i<4;i++){
        unsigned port=i+1U;
        if(info.port[port]!=SCE_CTRL_TYPE_DS3 &&
           info.port[port]!=SCE_CTRL_TYPE_DS4)continue;
        rc=sceCtrlPeekBufferPositive2((int)port,&pads[i],1);
        if((uint32_t)rc==SCE_CTRL_ERROR_NO_DEVICE){
            /* The controller may detach after the topology snapshot.
             * A failed SDK read need not leave its output buffer clear. */
            memset(&pads[i],0,sizeof(pads[i]));
            continue;
        }
        if(rc!=1)return rc<0?rc:-1;
        valid[i]=1;
    }
    return 0;
}

int t64v_vita_session_poll_tv_m728(T64VRawPad out[4])
{
    if(!out)return -1;
    SceCtrlData pads[4]={{0}};
    uint8_t valid[4]={0};
    int rc=sample_tv(pads,valid);
    return rc?rc:t64v_vita_session_map_m553(pads,valid,out);
}
#ifdef T64V_ATTACK_CONTROLS_M963
int t64v_vita_session_poll_tv_attack_m963(T64VVitaAttackControlsM963 *controls,
    unsigned eligible,T64VRawPad out[4])
{
    const T64VBoardBuffer regions[]={{controls,sizeof(*controls)},{out,4*sizeof(*out)}};
    if((eligible&~15U)||!t64v_board_buffers_disjoint(regions,2))return -1;
    SceCtrlData pads[4]={{0}};
    uint8_t valid[4]={0};
    int rc=sample_tv(pads,valid);
    return rc?rc:t64v_vita_session_map_attack_m963(controls,pads,valid,eligible,out);
}
#endif
