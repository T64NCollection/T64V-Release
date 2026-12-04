#include "t64v_cold_graphics_read_m625.h"
#include "../../romloader/t64v_board_buffers_internal.h"
#include "../recovered/marked_rows.h"
#include <string.h>
#include <stdlib.h>
typedef struct {uint32_t address;void *out;size_t size;} Read;
static int matches(const Read *r,uint32_t base,size_t n)
{
    return r->address>=base&&r->address-base<=n&&r->size<=n-(r->address-base);
}
static int bytes(const Read *r,uint32_t base,const void *src,size_t n)
{
    if(!matches(r,base,n))return 0;
    memcpy(r->out,(const uint8_t *)src+r->address-base,r->size);return 1;
}
static int words(const Read *r,uint32_t base,const uint32_t *src,size_t n)
{
    if(!matches(r,base,n*4))return 0;
    uint8_t *p=r->out;size_t off=r->address-base;
    for(size_t i=0;i<r->size;i++){
        size_t j=off+i;
        p[i]=(uint8_t)(src[j/4]>>(24-8*(j%4)));
    }
    return 1;
}
typedef int (*Visit)(void *,uint32_t,const void *,size_t,unsigned);
static int regions(const T64VColdGraphicsM623 *g,Visit visit,void *ctx)
{
#define SPAN(addr,data,n,kind) do{int rc=visit(ctx,(addr),(data),(n),(kind));if(rc)return rc;}while(0)
#define BYTES(addr,data) SPAN(addr,data,sizeof(data),0)
#define WORDS(addr,data,count) SPAN(addr,data,(count)*4U,1)
    /* Context A fixed globals and resident allocations. Preserve holes. */
    BYTES(0x800dda38U,g->a_data.glyph);
    WORDS(0x800de048U,g->a.resource_guest,1);
    WORDS(0x800de050U,g->a.resource_guest+1,5);
    WORDS(0x800de064U,g->a_data.command_table,2);
    WORDS(0x800de070U,g->a_data.command_table+2,8);
    WORDS(0x800de090U,g->texture_guest,26);
    WORDS(0x800dd560U,g->texture_guest+26,105);
    WORDS(0x800dd708U,g->texture_guest+131,53);
    WORDS(0x800dda28U,g->atlas_data.table,3);
    BYTES(g->a.resource_guest[0],g->a_data.glyph_payload);
    for(unsigned i=0;i<4;i++)BYTES(g->a.resource_guest[i+1],g->a_data.direct[i]);
    BYTES(g->a.resource_guest[5],g->a_data.direct_tail);
    BYTES(g->a.copy_guest,g->a_data.copied);BYTES(g->a.command_guest,g->a_data.commands);
    for(unsigned i=0;i<184;i++){
        const T64VBootRepackM616 *t=&g->textures.texture[i];
        if(t->payload_bytes>sizeof(t->payload))return -1;
        SPAN(g->texture_guest[i],t->payload,t->payload_bytes,0);
    }
    BYTES(g->atlas.commands_guest,g->atlas_data.commands);
    BYTES(g->atlas.strip_guest,g->atlas_data.strip);BYTES(g->atlas.linear_guest,g->atlas_data.linear);
    /* Context B globals: pattern, backdrops, icon/overlay and tail lists. */
    BYTES(0x800dedc0U,g->b_data.pattern);WORDS(0x800df5c0U,g->b_data.table,5);
    WORDS(0x800df5d4U,g->tail_data.indexed_table,3);
    WORDS(0x800df5e0U,g->icons_data.table,3);
    WORDS(0x800df5ecU,&g->overlay_data.command_guest,1);
    WORDS(0x800df5f0U,&g->icons_data.retained_guest,1);
    WORDS(0x800deb9cU,g->tail_data.rgba_table,2);
    BYTES(0x800debc0U,g->tail_data.palette);
    BYTES(g->b.command_guest,g->b_data.commands);
    for(unsigned i=0;i<5;i++)BYTES(g->b.source_guest[i],g->b_data.source[i]);
    BYTES(g->icons.command_guest,g->icons_data.commands);BYTES(g->icons.pixel_guest,g->icons_data.pixels);
    BYTES(g->icons.retained_guest,g->icons_data.retained);
    BYTES(g->overlay.command_guest,g->overlay_data.commands);
    for(unsigned i=0;i<6;i++){
        unsigned n=g->overlay_data.payload_bytes[i];
        if(n>sizeof(g->overlay_data.source[i]))return -1;
        SPAN(g->overlay.source_guest[i],g->overlay_data.source[i],n,0);
    }
    for(unsigned i=0;i<2;i++){
        BYTES(g->tail.command_guest[i],g->tail_data.rgba_commands[i]);
        BYTES(g->tail.pixel_guest[i],g->tail_data.rgba[i]);
    }
    BYTES(g->tail.command_guest[2],g->tail_data.indexed_commands);
    BYTES(g->tail.pixel_guest[2],g->tail_data.indexed);
    /* Startup worker resident block textures and their 44 original lists. */
    WORDS(0x800de808U,g->session.boot.resources.command_table,44);
    BYTES(g->session.boot.resources.copied_base,g->session.boot.resources.copied);
    BYTES(g->session.boot.resources.command_base,g->session.boot.resources.commands);
    /* Context C global source allocation and per-tile display-list words. */
    WORDS(0x800de720U,g->c.pixels,1);WORDS(0x800de72cU,g->c_data.large_table,40);
    WORDS(0x800de7ccU,g->c.pixels+1,1);WORDS(0x800de7d4U,g->c_data.small_table,10);
    BYTES(g->c.pixels[0],g->c_data.large);BYTES(g->c.commands[0],g->c_data.large_cmd);
    BYTES(g->c.pixels[1],g->c_data.small);BYTES(g->c.commands[1],g->c_data.small_cmd);
#undef WORDS
#undef BYTES
#undef SPAN
    return 0;
}
static int legacy(void *ctx,uint32_t base,const void *src,size_t n,unsigned kind)
{
    return kind?words(ctx,base,src,n/4U):bytes(ctx,base,src,n);
}
int t64v_cold_graphics_read_m625(const T64VColdGraphicsM623 *g,uint32_t address,void *out,size_t n)
{
    const T64VBoardBuffer r[]={{g,sizeof(*g)},{out,n}};
    if(!n||!t64v_board_buffers_disjoint(r,2)||g->hook_mask!=15U||n>UINT32_MAX-address)return -1;
    Read q={address,out,n};
    return regions(g,legacy,&q)==1?0:-1;
}
int t64v_cold_graphics_read32_m625(void *ctx,uint32_t address,uint32_t *out)
{
    const T64VColdGraphicsM623 *g=ctx;
    const T64VBoardBuffer r[]={{g,sizeof(*g)},{out,sizeof(*out)}};
    if(!t64v_board_buffers_disjoint(r,2)||(address&3U))return -1;
    uint8_t b[4];int rc=t64v_cold_graphics_read_m625(g,address,b,4);
    if(!rc)*out=t64v_read_be32(b);
    return rc;
}

typedef struct {const T64VColdGraphicsM623 *g;T64VColdGraphicsIndexM668 *index;} Build;
static int add(void *ctx,uint32_t base,const void *src,size_t n,unsigned kind)
{
    Build *b=ctx;T64VColdGraphicsIndexM668 *i=b->index;
    uintptr_t offset=(uintptr_t)src-(uintptr_t)b->g;
    if(!n||base<0x80000000U||base>=0x80400000U||n>0x80400000U-base||
        offset>sizeof(*b->g)||n>sizeof(*b->g)-offset||i->count>=T64V_GRAPHICS_INDEX_CAP_M668)return -1;
    i->entries[i->count++]=(T64VColdGraphicsRegionM668){base,(uint32_t)n,(uint32_t)offset,kind};
    return 0;
}
static int order(const void *a,const void *b)
{
    uint32_t x=((const T64VColdGraphicsRegionM668 *)a)->base,y=((const T64VColdGraphicsRegionM668 *)b)->base;
    return x<y?-1:x>y;
}
int t64v_cold_graphics_index_m668(const T64VColdGraphicsM623 *g,T64VColdGraphicsIndexM668 *out)
{
    const T64VBoardBuffer r[]={{g,sizeof(*g)},{out,sizeof(*out)}};
    if(!t64v_board_buffers_disjoint(r,2)||g->hook_mask!=15U)return -1;
    T64VColdGraphicsIndexM668 i={0};Build b={g,&i};
    if(regions(g,add,&b)||!i.count)return -1;
    qsort(i.entries,i.count,sizeof(i.entries[0]),order);
    for(unsigned j=1;j<i.count;j++)if(i.entries[j-1].base+i.entries[j-1].size>i.entries[j].base)return -1;
    i.owner=g;*out=i;return 0;
}
int t64v_cold_graphics_read_indexed_m668(const T64VColdGraphicsIndexM668 *i,uint32_t address,void *out,size_t n)
{
    if(!i||!i->owner||!n||n>UINT32_MAX-address||!i->count||i->count>T64V_GRAPHICS_INDEX_CAP_M668)return -1;
    const T64VColdGraphicsM623 *g=i->owner;
    const T64VBoardBuffer r[]={{g,sizeof(*g)},{i,sizeof(*i)},{out,n}};
    if(!t64v_board_buffers_disjoint(r,3)||g->hook_mask!=15U)return -1;
    unsigned low=0,high=i->count;
    while(low<high){
        unsigned mid=low+(high-low)/2U;
        if(i->entries[mid].base<=address)low=mid+1;else high=mid;
    }
    if(!low)return -1;
    const T64VColdGraphicsRegionM668 *e=&i->entries[low-1];
    if(e->offset>sizeof(*g)||e->size>sizeof(*g)-e->offset||e->kind>1||
        (e->kind&&(e->offset%4U||e->size%4U)))return -1;
    Read q={address,out,n};
    const uint8_t *data=(const uint8_t *)g+e->offset;
    return legacy(&q,e->base,data,e->size,e->kind)?0:-1;
}
