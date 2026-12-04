#include "t64v_board_draw_highlight_m632.h"
#include "t64v_board_buffers_internal.h"
#include "t64v_shape5_rom.h"
#include "../src/recovered/scene_game_draw_m630.h"
#include "../src/recovered/shape5.h"
#include "../src/recovered/marked_rows.h"
#include <string.h>
static void call(T64VBoardHighlightM632 *r,uint32_t list)
{
    r->words[r->word_count++]=0x06000000U;r->words[r->word_count++]=list;r->next_cursor+=8;
}
static int valid(uint32_t p){return !(p&7U)&&p>=0x80000000U&&p<0x80400000U;}
int t64v_board_draw_highlight_m632(T64VRom *rom,const uint8_t *s,size_t sn,const uint8_t *b,size_t bn,uint32_t cursor,T64VBoardHighlightM632 *out)
{
    if(!rom||!rom->fully_verified||sn<360||bn<2292||(cursor&7U)||cursor>UINT32_MAX-56U)return -1;
    const T64VBoardBuffer rr[]={{rom,sizeof(*rom)},{rom->cache,rom->cache_size},{s,360},{b,2292},{out,sizeof(*out)}};
    if(!t64v_board_buffers_disjoint(rr,5)||!b[788]||!b[789])return -1;
    T64VBoardHighlightM632 r={.next_cursor=cursor};
    call(&r,0x80045b98U);
    if(t64v_read_be16(b+738)){
        uint32_t p=t64v_read_be32(b+8);if(!valid(p))return -1;call(&r,p);
    }
    if(t64v_read_be16(s+4)<2){
        uint32_t p=t64v_read_be32(b+4);if(!valid(p))return -1;call(&r,p);
    }
    call(&r,0x80045c80U);
    if(b[714]&&(t64v_read_be16(s+28)<3||(!t64v_read_be16(s+68)&&!t64v_read_be16(s+70)))){
        uint8_t shape[25];
        if(t64v_rom_shape5_load(rom,t64v_read_be16(b+840),t64v_read_be16(b+844),
            t64v_read_be16(b+850),b[708],shape))return -1;
        unsigned nonempty=0;for(unsigned i=0;i<25;i++)nonempty|=shape[i];if(!nonempty)return -1;
        uint32_t bounds=t64v_shape5_packed_bounds(shape);
        int32_t scale=t64v_read_be16(b+842)?2:1;
        int32_t col=t64v_read_be16(b+856),x=t64v_read_be16(b+796),y=t64v_read_be16(b+798);
        r.left=x+8*(col+scale*(int32_t)((bounds>>8)&255U));
        r.right=x+8*(col+scale*(int32_t)((bounds&255U)+1U));
        r.top=y+48;r.bottom=y+8*t64v_read_be16(b+886);
        T64VRectPacketM630 p;
        if(t64v_rect_packet_m630(r.next_cursor,r.left,r.top,r.right,r.bottom,0,0,&p))return -1;
        memcpy(r.words+r.word_count,p.words,sizeof(p.words));r.word_count+=6;r.next_cursor=p.next_cursor;r.highlight=1;
    }
    *out=r;return 0;
}
