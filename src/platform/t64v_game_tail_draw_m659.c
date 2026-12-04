#include "t64v_game_tail_draw_m659.h"
#include "../recovered/scene_game_tail_m658.h"
#include "../recovered/alternate_text_pipeline.h"
#include "../recovered/alternate_texture_rectangle.h"
#include "../recovered/marked_rows.h"
#include "../../romloader/t64v_board_buffers_internal.h"
#include <stdio.h>
#include <string.h>
typedef struct {
    T64VGameTailDrawM659 r;
    const T64VTextPreview *font;
    uint32_t lists[41];
    int error;
} Draw;
static void emit(void *ctx,uint32_t addr,uint32_t op,uint32_t arg)
{
    Draw *d=ctx;
    if(d->error||d->r.word_count>2046U||addr!=d->r.next_cursor||addr>UINT32_MAX-8U){d->error=1;return;}
    d->r.words[d->r.word_count++]=op;d->r.words[d->r.word_count++]=arg;d->r.next_cursor+=8;
}
static int label(Draw *d,const uint8_t *s,size_t n,int x,int y,uint32_t style,uint32_t rgba)
{
    const uint8_t *end=memchr(s,0,n);if(!end)return -1;
    for(const uint8_t *p=s;p<end;p++){
        if(*p>=sizeof(d->font->selectors))return -1;
        unsigned k=d->font->selectors[*p];if(k>40)return -1;
        if(k&&((d->lists[k]&7U)||d->lists[k]<0x80000000U||d->lists[k]>=0x80400000U))return -1;
    }
    unsigned fixed=(style>>16)&255U,spacing=style>>24;
    if(fixed){
        int len=(int)(end-s);if(!len)return 0;
        int total=len*(int)fixed+(len-1)*(int)spacing;
        if((style&3U)==0)x-=total;
        else if((style&3U)>=2)x-=total/2;
        int previous=0,pending=1;
        for(int i=0;i<len;i++,x+=(int)(fixed+spacing)){
            unsigned k=d->font->selectors[s[i]];if(!k)continue;
            if(pending){
                emit(d,d->r.next_cursor,0xe7000000U,0);
                emit(d,d->r.next_cursor,0xfa000000U,rgba);
                emit(d,d->r.next_cursor,0xe7000000U,0);pending=0;
            }
            if((int)k!=previous){emit(d,d->r.next_cursor,0x06000000U,d->lists[k]);previous=(int)k;}
            int diff=(int)fixed-d->font->widths[k];
            int shift=diff>=0?diff/2:-1-(-(diff+1))/2;
            T64VAlternateTextureRectangle q;
            t64v_alternate_texture_rectangle_words((uint32_t)(x+shift)*4U,d->font->widths[k]*4U,
                ((uint32_t)y*4U+64U)&4095U,((uint32_t)y*4U+12U)&4095U,&q);
            emit(d,d->r.next_cursor,q.rectangle_word0,q.rectangle_word1);
            emit(d,d->r.next_cursor,q.half1_word0,q.half1_word1);
            emit(d,d->r.next_cursor,q.half2_word0,q.half2_word1);
        }
        return d->error?-1:0;
    }
    T64VAlternateTextCommandState state={.cursor=d->r.next_cursor,.color_pending=1};
    T64VAlternateTextLayout layout;
    if(t64v_alternate_text_pipeline(s,n,d->font->selectors,sizeof(d->font->selectors),
        d->font->widths,sizeof(d->font->widths),d->lists,41,(uint32_t)x,(uint32_t)y,spacing,style&3U,
        rgba,&state,&layout,emit,d)||d->error||state.cursor!=d->r.next_cursor)return -1;
    return 0;
}
static int rom_label(T64VRom *rom,Draw *d,uint32_t addr,int x,int y,uint32_t style,uint32_t rgba)
{
    uint8_t text[32];
    if(addr<0x8004b808U||addr>0x8004b8ccU||t64v_rom_read(rom,addr-0x7ffff400U,text,sizeof(text)))return -1;
    return label(d,text,sizeof(text),x,y,style,rgba);
}
static int number(Draw *d,int32_t v,int x,int y,uint32_t style)
{
    char text[16];int n=snprintf(text,sizeof(text),"%d",(int)v);
    if(n<0||(size_t)n>=sizeof(text))return -1;
    return label(d,(const uint8_t *)text,(size_t)n+1U,x,y,style,UINT32_MAX);
}
static int records(T64VRom *rom,Draw *d,const T64VGameTailM658 *tail)
{
    uint8_t bytes[36];if(t64v_rom_read(rom,tail->object-0x7ffff400U,bytes,sizeof(bytes)))return -1;
    int setup=0;
    for(unsigned i=0;i<2;i++){
        const uint8_t *p=bytes+i*16;uint32_t addr=t64v_read_be32(p);
        if(!addr)return 0;
        uint32_t color=t64v_read_be16(p+14)?0xff7f7fffU:t64v_read_be16(p+12)?0x9f9fffffU:
            i==(unsigned)tail->selection?UINT32_MAX:0x7f7f7fffU;
        if(!t64v_read_be16(p+14)){
            unsigned alpha=((color&255U)*tail->factor+127U)/255U;
            if(!(tail->mask&(1U<<i)))alpha=(alpha+1U)/3U;
            color=(color&0xffffff00U)|alpha;
        }
        if(!(color&255U))continue;
        if(!setup){emit(d,d->r.next_cursor,0x06000000U,0x80045aa0U);setup=1;}
        if(rom_label(rom,d,addr,t64v_read_be16(p+4),t64v_read_be16(p+6),t64v_read_be32(p+8),color))return -1;
    }
    return t64v_read_be32(bytes+32)?-1:0;
}
static int scores(T64VRom *rom,Draw *d,const T64VColdGraphicsM623 *g,const T64VGameTailM658 *tail)
{
    unsigned category=tail->object;int mode=tail->selection;
    if(category>2||mode<0||mode>2)return -1;
    unsigned off=28U+120U*category+40U*(unsigned)mode;
    const uint8_t *data=g->session.save.working+off;
    emit(d,d->r.next_cursor,0x06000000U,0x80045aa0U);
    const uint32_t cat[]={0x8004b884U,0x8004b88cU,0x8004b898U},type[]={0x8004b8a4U,0x8004b8acU,0x8004b8b4U};
    if(rom_label(rom,d,cat[category],160,34,2,0xa7a7dfffU)||rom_label(rom,d,type[mode],224,34,1,0xa7a7dfffU)||
       rom_label(rom,d,0x8004b8bcU,114,64,1,0x91d5adffU)||rom_label(rom,d,0x8004b8c4U,177,64,1,0x91d5adffU)||
       rom_label(rom,d,0x8004b8ccU,219,64,1,0x91d5adffU))return -1;
    for(unsigned i=0;i<5;i++){
        const uint8_t *p=data+8*i;uint8_t name[4]={p[4],p[5],p[6],0};int y=85+18*(int)i;
        uint32_t raw=t64v_read_be32(p);int32_t value=raw<=INT32_MAX?(int32_t)raw:(int32_t)((int64_t)raw-INT64_C(4294967296));
        if(number(d,(int32_t)i+1,87,y,2)||number(d,value,166,y,0x80000U)||
           label(d,name,sizeof(name),181,y,0x80001U,UINT32_MAX)||number(d,p[7],243,y,0x80000U))return -1;
    }
    return d->error?-1:0;
}
int t64v_game_tail_draw_m659(T64VRom *rom,const T64VColdGraphicsM623 *g,const T64VBoardAssetsM649 *a,uint32_t cursor,T64VGameTailDrawM659 *out)
{
    if(!rom||!rom->fully_verified)return -1;
    const T64VBoardBuffer rr[]={{rom,sizeof(*rom)},{rom->cache,rom->cache_size},{g,sizeof(*g)},{a,sizeof(*a)},{out,sizeof(*out)}};
    if(!t64v_board_buffers_disjoint(rr,5)||!a->ready||g->hook_mask!=15)return -1;
    T64VGameTailM658 tail;
    if(t64v_game_tail_m658(g->session.frame.setup.scene,360,g->tail_data.indexed_table,cursor,&tail))return -1;
    Draw d={.r={.next_cursor=cursor},.font=&a->font};
    memcpy(d.lists+1,g->c_data.large_table,160);
    if(tail.word_count)emit(&d,cursor,tail.words[0],tail.words[1]);
    if(tail.function==0x800222e8U&&records(rom,&d,&tail))return -1;
    if(tail.function==0x80023190U&&scores(rom,&d,g,&tail))return -1;
    if(d.error)return -1;
    *out=d.r;return 0;
}
