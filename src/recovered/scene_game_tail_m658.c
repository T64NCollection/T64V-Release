#include "scene_game_tail_m658.h"
#include "marked_rows.h"
static int list(T64VGameTailM658 *r,uint32_t p)
{
    if((p&7U)||p<0x80000000U||p>=0x80400000U||r->next_cursor>UINT32_MAX-8U)return -1;
    r->words[0]=0x06000000U;r->words[1]=p;r->word_count=2;r->next_cursor+=8;return 0;
}
int t64v_game_tail_m658(const uint8_t *s,size_t n,const uint32_t tables[3],uint32_t cursor,T64VGameTailM658 *out)
{
    if(!s||n<360||!tables||!out||(cursor&7U))return -1;
    int phase=t64v_read_be16(s+20);if(phase!=5&&phase!=7&&phase!=9)return -1;
    unsigned mode=(uint16_t)t64v_read_be16(s+28);T64VGameTailM658 r={.next_cursor=cursor};
    if(mode<3){if(list(&r,tables[2]))return -1;}
    else if((mode==3&&(t64v_read_be16(s+68)||t64v_read_be16(s+70)))||mode==10){
        if(list(&r,tables[mode==3?0:1]))return -1;
        r.function=0x800222e8U;r.object=mode==3?0x80048004U:0x80048034U;
        r.factor=255;r.mask=255;r.selection=s[329];
    }else if(mode==11){
        r.function=0x80023190U;r.object=(unsigned)(phase-5)/2;r.selection=t64v_read_be16(s+52+2*r.object);
    }
    *out=r;return 0;
}
