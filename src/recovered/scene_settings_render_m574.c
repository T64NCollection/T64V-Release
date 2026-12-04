#include "scene_settings_render_m574.h"
#include "marked_rows.h"
#include "../../romloader/t64v_board_buffers_internal.h"
int t64v_original_settings_render_m574(const uint8_t *s,size_t bytes,T64VSettingsRenderM574 *out)
{
    if(bytes<360)return -1;
    const T64VBoardBuffer r[]={{s,360},{out,sizeof(*out)}};
    if(!t64v_board_buffers_disjoint(r,2))return -1;
    int cat=t64v_read_be16(s+40),port=t64v_read_be16(s+62);
    if(cat<0||cat>2||port<0||port>3||t64v_read_be16(s+20)!=6+2*cat||
       t64v_read_be16(s+42)!=2||t64v_read_be16(s+46+2*cat)!=0)return -1;
    int type=t64v_read_be16(s+52+2*cat);
    if(type<0||type>2)return -1;
    const uint8_t *p=s+72+64*port;
    unsigned rows=1U+(cat==1)+(type==1),row=p[62];
    if(row>=rows)return -1;
    static const uint32_t tables[]={0x80046ea8U,0x800470a8U,0x80047118U};
    static const unsigned counts[]={31,6,7};
    T64VSettingsRenderM574 q={0};
    q.label_count=4;
    q.labels[0]=(T64VSetupRenderListM570){0x80046bf8U+48U*(unsigned)cat,255,-1,1};
    q.labels[1]=(T64VSetupRenderListM570){0x80046d08U,255,-1,1};
    q.labels[2]=(T64VSetupRenderListM570){0x80047c78U,255,-1,type+1};
    q.labels[3]=(T64VSetupRenderListM570){
        cat==1?(type==1?0x80046e68U:0x80046e38U):(type==1?0x80046e08U:0x80046de8U),255,-1,(int32_t)row};
    q.count=rows;
    for(unsigned i=0;i<rows;i++){
        unsigned j=cat==1&&type!=1?2*i:i;
        unsigned v=p[26+9*cat+3*type+j];
        if(v>=counts[j])return -1;
        q.values[i]=(T64VSettingsValueM574){tables[j],i==row,v};
    }
    *out=q;return 0;
}
