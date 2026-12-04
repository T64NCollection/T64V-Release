#include "t64v_board_draw_pieces_m637.h"
#include "t64v_shape5_rom.h"
#include "t64v_board_buffers_internal.h"
#include "../src/recovered/marked_rows.h"
#include <string.h>
static void call(T64VBoardPiecesM637 *r,uint32_t list)
{
    r->words[r->word_count++]=0x06000000U;r->words[r->word_count++]=list;r->next_cursor+=8;
}
static int piece(T64VRom *rom,const uint8_t *b,T64VBoardPiecesM637 *r,const T64VClipRectM633 *clip,int preview,int32_t x,int32_t y)
{
    if(x<INT16_MIN||x>32687||y<INT16_MIN||y>32687)return -1;
    unsigned group=preview?870:840,variant=preview?878:844,selector=preview?882:850,size=preview?872:842;
    uint8_t shape[25];T64VPieceDrawM635 p;
    if(t64v_rom_shape5_load(rom,t64v_read_be16(b+group),t64v_read_be16(b+variant),t64v_read_be16(b+selector),b[708],shape)||
       t64v_piece_draw_m635(r->next_cursor,clip,t64v_read_be16(b+size),shape,(int16_t)x,(int16_t)y,&p))return -1;
    memcpy(r->words+r->word_count,p.words,p.word_count*4U);r->word_count+=p.word_count;r->next_cursor=p.next_cursor;
    if(preview)r->preview_cells=p.visible_cells;else r->active_cells=p.visible_cells;
    return 0;
}
static int valid(uint32_t p){return !(p&7U)&&p>=0x80000000U&&p<0x80400000U;}
int t64v_board_draw_pieces_m637(T64VRom *rom,const uint8_t *b,size_t bn,const uint32_t table[44],uint32_t cursor,uint32_t last_list,uint32_t last_setup,T64VBoardPiecesM637 *out)
{
    if(!rom||!rom->fully_verified||bn<2292||(cursor&7U)||cursor>UINT32_MAX-1232U)return -1;
    const T64VBoardBuffer rr[]={{rom,sizeof(*rom)},{rom->cache,rom->cache_size},{b,2292},{table,176},{out,sizeof(*out)}};
    if(!t64v_board_buffers_disjoint(rr,5))return -1;
    int x=t64v_read_be16(b+796),y=t64v_read_be16(b+798),w=t64v_read_be16(b+884),h=t64v_read_be16(b+886);
    if(w<1||w>20||h<7||h>32||x< -512||x>512||y< -512||y>512)return -1;
    int p=t64v_read_be16(b+880),a=t64v_read_be16(b+846);
    if(p<0||p>21||a<0||a>21||!valid(table[2*p+1])||!valid(table[2*a]))return -1;
    T64VClipRectM633 clip={(int16_t)x,(int16_t)(y+48),(int16_t)(x+8*w),(int16_t)(y+8*h)};
    T64VBoardPiecesM637 r={.next_cursor=cursor};
    uint32_t list=table[2*p+1],setup=t64v_read_be16(b+872)?0x80045b58U:0x80045b78U;
    if(last_list!=list)call(&r,list);
    if(last_setup!=setup)call(&r,setup);
    r.preview_x=x+8*t64v_read_be16(b+874);r.preview_y=y+8*t64v_read_be16(b+876)-(b[709]?8:16);
    if(piece(rom,b,&r,&clip,1,r.preview_x,r.preview_y))return -1;
    int fall=t64v_read_be16(b+862),period=t64v_read_be16(b+806);
    if(!b[709]&&fall>0){if(period<=0)return -1;r.fall_offset=(fall*8+period/2)/period;}
    last_list=list;last_setup=setup;
    list=table[2*a];setup=t64v_read_be16(b+842)?0x80045b58U:0x80045b78U;
    if(last_list!=list)call(&r,list);
    if(last_setup!=setup)call(&r,setup);
    r.active_x=x+8*t64v_read_be16(b+856);r.active_y=y+8*t64v_read_be16(b+858)-r.fall_offset;
    if(piece(rom,b,&r,&clip,0,r.active_x,r.active_y))return -1;
    r.last_setup=setup;*out=r;return 0;
}
