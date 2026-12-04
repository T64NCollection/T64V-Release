#include "scene_setup_render_request_m570.h"
#include "marked_rows.h"
#include "../../romloader/t64v_board_buffers_internal.h"
int t64v_original_setup_render_request_m570(const uint8_t *s,size_t bytes,T64VSetupRenderRequestM570 *out)
{
    if(bytes<360)return -1;
    const T64VBoardBuffer r[]={{s,360},{out,sizeof(*out)}};
    if(!t64v_board_buffers_disjoint(r,2))return -1;
    int phase=t64v_read_be16(s+20),cat=t64v_read_be16(s+40),
        stage=t64v_read_be16(s+42),mask=t64v_read_be16(s+58);
    if(cat<0||cat>2||phase!=6+2*cat||stage<0||stage>1)return -1;
    int players=t64v_read_be16(s+46+2*cat);
    if(players<0||players>1||(stage==1&&players!=0))return -1;
    T64VSetupRenderRequestM570 q={0};
    q.lists[q.count++]=(T64VSetupRenderListM570){0x80046BF8U+48U*(unsigned)cat,255,-1,1};
    if(stage==0){
        q.lists[q.count++]=(T64VSetupRenderListM570){cat==2?0x80046CC8U:0x80046C88U,255,mask,players+1};
    }else{
        int kind=t64v_read_be16(s+52+2*cat);
        if(kind<0||kind>2)return -1;
        q.lists[q.count++]=(T64VSetupRenderListM570){0x80046D08U,255,-1,1};
        q.lists[q.count++]=(T64VSetupRenderListM570){0x80046D98U,255,mask,kind+1};
    }
    *out=q;return 0;
}
