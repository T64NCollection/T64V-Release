#include "scene_common_border_m661.h"
#include "scene_game_draw_m630.h"
#include "marked_rows.h"
#include <string.h>
static void pair(T64VCommonBorderM661 *r,uint32_t op,uint32_t arg)
{
    r->words[r->word_count++]=op;r->words[r->word_count++]=arg;r->next_cursor+=8;
}
static int rect(T64VCommonBorderM661 *r,int l,int t,int right,int b)
{
    T64VRectPacketM630 p;
    if(t64v_rect_packet_m630(r->next_cursor,l,t,right,b,1024,1024,&p))return -1;
    p.words[3]=((uint32_t)l<<21)|(((uint32_t)t<<5)&65535U);
    memcpy(r->words+r->word_count,p.words,24);r->word_count+=6;r->next_cursor=p.next_cursor;return 0;
}
int t64v_common_border_m661(const uint8_t *s,size_t n,uint32_t cursor,T64VCommonBorderM661 *out)
{
    if(!s||n<360||!out||(cursor&7U)||cursor>UINT32_MAX-616U)return -1;
    int phase=t64v_read_be16(s+20);
    if(phase!=5&&phase!=7&&phase!=9)return -1;
    T64VCommonBorderM661 r={.next_cursor=cursor};
    for(unsigned i=0;i<4;i++){
        const uint8_t *p=s+64*i;
        if(!p[94])continue;
        int m=t64v_read_be16(p+72),x=t64v_read_be16(p+74),y=t64v_read_be16(p+76),
            w=t64v_read_be16(p+78),h=t64v_read_be16(p+80);
        if(!r.visible)pair(&r,0x06000000U,0x80046af0U);
        pair(&r,0xfd100000U,0x800df5f8U+64U*(p[95]&3U));
        pair(&r,0xe8000000U,0);pair(&r,0xf5000100U,0x07000000U);
        pair(&r,0xe6000000U,0);pair(&r,0xf0000000U,0x073fc000U);
        pair(&r,0xe7000000U,0);pair(&r,0xe7000000U,0);
        if(rect(&r,x-m,y-m,x+w+m,y)||rect(&r,x-m,y+h,x+w+m,y+h+m)||
           rect(&r,x-m,y,x,y+h)||rect(&r,x+w,y,x+w+m,y+h))return -1;
        r.visible++;
    }
    *out=r;return 0;
}
