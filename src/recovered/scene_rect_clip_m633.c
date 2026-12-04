#include "scene_rect_clip_m633.h"
int t64v_rect_clip_m633(uint32_t cursor,int16_t x0,int16_t y0,int16_t x1,int16_t y1,int32_t dx,int32_t dy,const T64VClipRectM633 *c,unsigned bias,T64VRectPacketM630 *out)
{
    if(!c||!out||bias>1||(cursor&7U)||cursor>UINT32_MAX-24U||c->left>=c->right||c->top>=c->bottom)return -1;
    T64VRectPacketM630 r={.next_cursor=cursor};
    if(x0>=c->right||y0>=c->bottom||c->left>=x1+(int)bias||c->top>=y1+(int)bias){*out=r;return 1;}
    unsigned shift=dx==512?4U:5U;
    uint32_t s=0,t=0;
    if(x0<c->left){s=(uint32_t)(c->left-x0)<<shift;x0=c->left;}
    if(y0<c->top){t=(uint32_t)(c->top-y0)<<shift;y0=c->top;}
    if(x1>c->right-(int)bias)x1=(int16_t)(c->right-(int)bias);
    if(y1>c->bottom-(int)bias)y1=(int16_t)(c->bottom-(int)bias);
    if(t64v_rect_packet_m630(cursor,x0,y0,x1,y1,dx,dy,&r))return -1;
    r.words[3]=(s<<16)|(t&0xffffU);*out=r;return 0;
}
