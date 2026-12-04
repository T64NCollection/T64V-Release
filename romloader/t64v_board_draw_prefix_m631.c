#include "t64v_board_draw_prefix_m631.h"
#include "t64v_board_buffers_internal.h"
#include "../src/recovered/scene_game_draw_m630.h"
#include "../src/recovered/marked_rows.h"
#include <string.h>
static void call(T64VBoardDrawPrefixM631 *r,uint32_t list)
{
    r->words[r->word_count++]=0x06000000U;r->words[r->word_count++]=list;r->next_cursor+=8;
}
static int rectangle(T64VBoardDrawPrefixM631 *r,int32_t x,int32_t y,int32_t x2,int32_t y2)
{
    T64VRectPacketM630 p;
    if(r->word_count>26||t64v_rect_packet_m630(r->next_cursor,x,y,x2,y2,0,0,&p))return -1;
    memcpy(r->words+r->word_count,p.words,sizeof(p.words));r->word_count+=6;r->next_cursor=p.next_cursor;return 0;
}
int t64v_board_draw_prefix_m631(T64VRom *rom,const uint8_t *scene,size_t sn,const uint8_t *b,size_t bn,uint32_t cursor,T64VBoardDrawPrefixM631 *out)
{
    if(!rom||!rom->fully_verified||sn<360||bn<2292||(cursor&7U)||cursor>UINT32_MAX-128U)return -1;
    const T64VBoardBuffer rr[]={{rom,sizeof(*rom)},{rom->cache,rom->cache_size},{scene,360},{b,2292},{out,sizeof(*out)}};
    if(!t64v_board_buffers_disjoint(rr,5))return -1;
    T64VBoardDrawPrefixM631 r={.next_cursor=cursor,.stop_pc=0x8001bdfcU};
    if(!b[788]||!b[789]){*out=r;return 0;}
    int owner=t64v_read_be16(b+786),count=t64v_read_be16(scene+4);
    if(owner<0||owner>3)return -1;
    uint8_t p[4];if(t64v_rom_read(rom,0x80045dd8U-0x7ffff400U+4U*(unsigned)owner,p,4))return -1;
    uint32_t list=t64v_read_be32(b);
    if((list&7U)||list<0x80000000U||list>=0x80400000U)return -1;
    r.left=t64v_read_be16(b+796);
    r.top=(int16_t)(t64v_read_be16(b+798)+48);
    r.right=(int16_t)(r.left+8*t64v_read_be16(b+884));
    r.bottom=(int16_t)(t64v_read_be16(b+798)+8*t64v_read_be16(b+886));
    call(&r,0x80045bb8U);call(&r,t64v_read_be32(p));
    if(rectangle(&r,r.left,r.top,r.right-(count>=3?10:0),r.top+31))return -1;
    call(&r,0x80045c40U);call(&r,list);
    if(count>=3&&rectangle(&r,r.right-10,r.top,r.right,r.top+31))return -1;
    if(t64v_read_be16(b+782)){
        if(rectangle(&r,110,15,209,45)||rectangle(&r,110,48,209,64))return -1;
    }
    r.stop_pc=0x80019c74U;*out=r;return 0;
}
