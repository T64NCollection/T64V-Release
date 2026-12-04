#include "scene_game_draw_m630.h"
#include "marked_rows.h"
static uint32_t xy(int32_t x,int32_t y)
{
    return (((uint32_t)x*4U&0xfffU)<<12)|((uint32_t)y*4U&0xfffU);
}
int t64v_rect_packet_m630(uint32_t cursor,int32_t x0,int32_t y0,int32_t x1,int32_t y1,int32_t dx,int32_t dy,T64VRectPacketM630 *out)
{
    if(!out||(cursor&7U)||cursor>UINT32_MAX-24U)return -1;
    T64VRectPacketM630 r={{0xe4000000U|xy(x1,y1),xy(x0,y0),0xb4000000U,0,0xb3000000U,((uint32_t)dx<<16)|((uint32_t)dy&0xffffU)},cursor+24};
    *out=r;return 0;
}
int t64v_game_draw_route_m630(const uint8_t *scene,size_t n,uint32_t cursor,const uint32_t node[4],uint32_t list,const uint32_t returns[8],T64VGameDrawRouteM630 *out)
{
    if(!scene||!node||!returns||!out||n<360||(cursor&7U)||cursor>UINT32_MAX-8U)return -1;
    int phase=t64v_read_be16(scene+20);
    if(phase!=5&&phase!=7&&phase!=9)return -1;
    T64VGameDrawRouteM630 r={0};
    if(t64v_read_be16(scene+28)==11){
        if((list&7U)||list<0x80270800U||list>=0x80400000U)return -1;
        r.prefix[0]=0x06000000U;r.prefix[1]=list;r.prefix_count=1;cursor+=8;
    }
    for(unsigned i=0;i<8;i++){
        if((node[i%4]&3U)||(returns[i]&7U)||returns[i]<cursor)return -1;
        r.calls[i]=(T64VGameDrawCallM630){i<4?0x80019a58U:0x800195e4U,node[i%4],cursor};
        cursor=returns[i];
    }
    r.next_cursor=cursor;*out=r;return 0;
}
