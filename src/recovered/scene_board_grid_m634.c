#include "scene_board_grid_m634.h"
#include "marked_rows.h"
#include "../../romloader/t64v_board_buffers_internal.h"
#include <stdlib.h>
#include <string.h>
static void call(T64VGridDrawM634 *r,uint32_t list)
{
    r->words[r->word_count++]=0x06000000U;r->words[r->word_count++]=list;r->next_cursor+=8;
}
static int valid(uint32_t p){return !(p&7U)&&p>=0x80000000U&&p<0x80400000U;}
static int grid(const uint8_t *s,size_t sn,const uint8_t *b,size_t bn,const T64VGridListsM634 *l,uint32_t cursor,T64VGridDrawM634 *out,int disposable)
{
    if(!s||!b||!l||!out||sn<360||bn<2292||(cursor&7U)||cursor>UINT32_MAX-4U*T64V_GRID_WORDS_M634)return -1;
    const T64VBoardBuffer rr[]={{s,360},{b,2292},{l,sizeof(*l)},{out,sizeof(*out)}};
    if(!t64v_board_buffers_disjoint(rr,4))return -1;
    int width=t64v_read_be16(b+884),height=t64v_read_be16(b+886);
    int left=t64v_read_be16(b+796),y0=t64v_read_be16(b+798);
    if(width<0||width>20||height<0||height>32||left< -512||left>512||y0< -512||y0>512)return -1;
    T64VGridDrawM634 *r=disposable?out:malloc(sizeof(*r));if(!r)return -1;
    memset(r,0,sizeof(*r));
    r->next_cursor=cursor;r->last_setup=0x80045b58U;
    call(r,0x80045c18U);
    if(t64v_read_be16(s+28)>=3&&(t64v_read_be16(s+68)||t64v_read_be16(s+70))){
        r->stop_pc=0x8001a420U;if(!disposable){*out=*r;free(r);}return 0;
    }
    r->stop_pc=0x8001a20cU;
    T64VClipRectM633 clip={(int16_t)left,(int16_t)(y0+48),(int16_t)(left+width*8),(int16_t)(y0+height*8)};
    for(int y=0;y<height;y++)for(int x=0;x<width;x++){
        unsigned tag=b[888+y*20+x],k=tag&15U;
        if(!k||(tag&0xc0U))continue;
        unsigned style=tag&48U;if(style==32)continue;
        uint32_t bit=UINT32_C(1)<<x;
        uint32_t list=(t64v_read_be32(b+300+4*y)&bit)?l->alternate[k]:(t64v_read_be32(b+436+4*y)&bit)?l->alternate[0]:l->normal[k];
        if(!valid(list)){if(!disposable)free(r);return -1;}
        uint32_t setup=style==16?0x80045b58U:0x80045b78U;
        if(r->last_list!=list)call(r,list);
        if(r->last_setup!=setup)call(r,setup);
        r->last_list=list;r->last_setup=setup;r->cells++;
        int xx=left+x*8,yy=y0+y*8-b[1568+y*20+x],w=style==16?16:7,h=style==16?16:style==48?15:7;
        int dx=style==16?512:4096,dy=style==16||style==48?512:1024;
        T64VRectPacketM630 p;
        int rc;
        if(yy>=clip.top)rc=t64v_rect_packet_m630(r->next_cursor,xx,yy,xx+w,yy+h,dx,dy,&p);
        else if(clip.top>=clip.bottom)rc=1;
        else rc=t64v_rect_clip_m633(r->next_cursor,(int16_t)xx,(int16_t)yy,(int16_t)(xx+w),(int16_t)(yy+h),dx,dy,&clip,setup!=0x80045b58U,&p);
        if(rc<0){if(!disposable)free(r);return -1;}
        if(!rc){memcpy(r->words+r->word_count,p.words,sizeof(p.words));r->word_count+=6;r->next_cursor=p.next_cursor;r->rectangles++;}
    }
    if(!disposable){*out=*r;free(r);}return 0;
}

int t64v_board_grid_m634(const uint8_t *s,size_t sn,const uint8_t *b,size_t bn,const T64VGridListsM634 *l,uint32_t cursor,T64VGridDrawM634 *out)
{
    return grid(s,sn,b,bn,l,cursor,out,0);
}
int t64v_board_grid_scratch_m666(const uint8_t *s,size_t sn,const uint8_t *b,size_t bn,const T64VGridListsM634 *l,uint32_t cursor,T64VGridDrawM634 *out)
{
    return grid(s,sn,b,bn,l,cursor,out,1);
}
