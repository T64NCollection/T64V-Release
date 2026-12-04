#include "scene_common_icons_m660.h"
#include "scene_game_draw_m630.h"
#include "marked_rows.h"
#include <string.h>
int t64v_common_icons_m660(const uint8_t *scene,size_t size,const uint32_t list[2],uint32_t cursor,T64VCommonIconsM660 *out)
{
    if(!scene||size<360||!list||!out||(cursor&7U))return -1;
    T64VCommonIconsM660 r={.next_cursor=cursor};
    for(unsigned i=0;i<4;i++){
        const uint8_t *s=scene+64*i;
        if(!s[97])continue;
        for(unsigned j=0;j<2;j++){
            if((list[j]&7U)||list[j]<0x80000000U||list[j]>=0x80400000U||r.next_cursor>UINT32_MAX-32U)return -1;
            r.words[r.word_count++]=0x06000000U;r.words[r.word_count++]=list[j];r.next_cursor+=8;
            int x=t64v_read_be16(s+86+4*j),y=t64v_read_be16(s+88+4*j);
            T64VRectPacketM630 p;
            if(t64v_rect_packet_m630(r.next_cursor,x-(j==0),y,x+6+(int)j,y+9,4096,1024,&p))return -1;
            memcpy(r.words+r.word_count,p.words,24);r.word_count+=6;r.next_cursor=p.next_cursor;
        }
        r.visible++;
    }
    *out=r;return 0;
}
