#include "scene_piece_draw_m635.h"
#include <string.h>
int t64v_piece_draw_m635(uint32_t cursor,const T64VClipRectM633 *clip,int16_t large,const uint8_t shape[25],int16_t x,int16_t y,T64VPieceDrawM635 *out)
{
    if(!clip||!shape||!out||(cursor&7U)||cursor>UINT32_MAX-600U||
       clip->left>=clip->right||clip->top>=clip->bottom||x>32687||y>32687)return -1;
    T64VPieceDrawM635 r={.next_cursor=cursor};
    int stride=large?16:8,extent=large?16:7;
    for(int row=0;row<5;row++)for(int col=0;col<5;col++){
        if(!shape[row*5+col])continue;
        int16_t xx=(int16_t)(x+col*stride),yy=(int16_t)(y+row*stride);
        T64VRectPacketM630 p;
        int rc=t64v_rect_clip_m633(r.next_cursor,xx,yy,(int16_t)(xx+extent),(int16_t)(yy+extent),
            large?512:4096,large?512:1024,clip,large?0:1,&p);
        if(rc<0)return -1;
        if(!rc){memcpy(r.words+r.word_count,p.words,sizeof(p.words));r.word_count+=6;r.next_cursor=p.next_cursor;r.visible_cells++;}
    }
    *out=r;return 0;
}
