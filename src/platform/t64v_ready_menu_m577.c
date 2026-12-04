#include "t64v_ready_menu_m577.h"
#include "../../romloader/t64v_board_buffers_internal.h"
#include "../recovered/alternate_atlas_lz_stream.h"
#include "../recovered/alternate_indexed_atlas_resource.h"
#include <stdlib.h>
#include <string.h>
#define BIAS 0x7ffff400U
#define COMP_CAP 16384U
#define DECODE_CAP 7204U
typedef struct {
    T64VReadyAssetsM577 a;
    uint8_t stream[COMP_CAP],decoded[DECODE_CAP],expanded[216*32*2];
} Work;
static unsigned read16(const uint8_t *p){return ((unsigned)p[0]<<8)|p[1];}
static uint32_t rgba(const uint8_t *p)
{
    unsigned v=read16(p),r=(v>>11)&31,g=(v>>6)&31,b=(v>>1)&31;
    r=(r<<3)|(r>>2);g=(g<<3)|(g>>2);b=(b<<3)|(b>>2);
    return ((v&1)?0xff000000U:0U)|(b<<16)|(g<<8)|r;
}
int t64v_ready_key_m577(const uint8_t *s,size_t bytes,T64VReadyKeyM577 *out)
{
    if(bytes<360)return -1;
    const T64VBoardBuffer r[]={{s,360},{out,sizeof(*out)}};
    if(!t64v_board_buffers_disjoint(r,2))return -1;
    int cat=t64v_read_be16(s+40),sel=t64v_read_be16(s+38);
    if(cat<0||cat>2||t64v_read_be16(s+20)!=6+2*cat||t64v_read_be16(s+42)!=3||
       t64v_read_be16(s+46+2*cat)!=0||sel<0||sel>5)return -1;
    *out=(T64VReadyKeyM577){(unsigned)sel,31U^(1U<<(sel<4?sel:4))};
    return 0;
}
int t64v_ready_assets_m577(T64VRom *rom,T64VReadyAssetsM577 *out)
{
    if(!rom||!out||!rom->file||!rom->fully_verified)return -1;
    const T64VBoardBuffer r[]={{rom,sizeof(*rom)},{rom->cache,rom->cache_size},{out,sizeof(*out)}};
    if(!t64v_board_buffers_disjoint(r,3))return -1;
    Work *w=calloc(1,sizeof(*w));if(!w)return -1;
    int rc=-1;uint8_t handles[24],descriptors[96],dim[80],primitive[8],black[8];
    if(t64v_rom_read(rom,0x80041f94U-BIAS,handles,sizeof(handles))||
       t64v_rom_read(rom,0x80048184U-BIAS,descriptors,sizeof(descriptors))||
       t64v_rom_read(rom,0x800481ecU-BIAS,dim,sizeof(dim))||
       t64v_rom_read(rom,0x80046aa0U-BIAS,primitive,sizeof(primitive))||
       t64v_rom_read(rom,0x80046a30U-BIAS,black,sizeof(black)))goto done;
    if(t64v_read_be32(primitive)!=0xfa000000U)goto done;
    for(unsigned i=0;i<4;i++)if(read16(black+2*i)!=1)goto done;
    w->a.dim_rgba=t64v_read_be32(primitive+4);
    for(unsigned i=0;i<5;i++){
        uint32_t q[4];
        for(unsigned j=0;j<4;j++){q[j]=t64v_read_be32(dim+16*i+4*j);if(q[j]&3U||q[j]>1280U)goto done;}
        if(q[0]>=q[2]||q[1]>=q[3]||q[2]>1280||q[3]>960)goto done;
        w->a.dim[i]=(T64VReadyRectM577){q[0]/4,q[1]/4,q[2]/4,q[3]/4};
    }
    for(unsigned i=0;i<6;i++){
        const uint8_t *d=descriptors+16*i;
        uint32_t handle=t64v_read_be32(handles+4*i),n=t64v_read_be32(d),aw=t64v_read_be32(d+4),
            ah=t64v_read_be32(d+8),ptr=t64v_read_be32(d+12);
        if(!n||n>T64V_READY_REGIONS_M577-w->a.region_count||!aw||aw>216||!ah||ah>40||
           aw*ah>216*32||aw*ah>T64V_READY_PIXELS_M577-w->a.pixel_count||
           ptr<0x80000400U||ptr>0x8004e3b0U-16*n||handle>T64V_ROM_SIZE-COMP_CAP)goto done;
        size_t decoded=0;
        if(t64v_rom_read(rom,handle,w->stream,COMP_CAP)||
           t64v_alternate_atlas_lz_stream(w->stream,COMP_CAP,w->decoded,sizeof(w->decoded),&decoded)||
           read16(w->decoded)!=aw||read16(w->decoded+2)!=ah||
           t64v_alternate_indexed_atlas_resource(w->decoded,decoded,w->expanded,sizeof(w->expanded),0))goto done;
        unsigned off=w->a.pixel_count;
        for(unsigned j=0;j<aw*ah;j++)w->a.pixels[off+j]=rgba(w->expanded+2*j);
        w->a.pixel_count+=aw*ah;
        for(unsigned j=0;j<n;j++){
            uint8_t p[16];if(t64v_rom_read(rom,ptr-BIAS+16*j,p,sizeof(p)))goto done;
            unsigned sx=read16(p),sy=read16(p+2),rw=read16(p+4),rh=read16(p+6),x=read16(p+12),y=read16(p+14);
            if(!rw||!rh||sx+rw>aw||sy+rh>ah||x+rw>320||y+rh>240)goto done;
            w->a.regions[w->a.region_count++]=(T64VReadyRegionM577){sx,sy,rw,rh,x,y,aw,off};
        }
    }
    if(w->a.pixel_count!=T64V_READY_PIXELS_M577||w->a.region_count!=T64V_READY_REGIONS_M577)goto done;
    w->a.ready=1;*out=w->a;rc=0;
done:free(w);return rc;
}
static void dim_rect(uint32_t *p,T64VReadyRectM577 r,unsigned alpha)
{
    for(unsigned y=r.y0;y<r.y1;y++)for(unsigned x=r.x0;x<r.x1;x++){
        uint32_t c=p[320*y+x],v=0xff000000U;
        for(unsigned ch=0;ch<3;ch++)v|=((((c>>(8*ch))&255U)*(255-alpha)+127U)/255U)<<(8*ch);
        p[320*y+x]=v;
    }
}
static int ready_geometry(const T64VReadyAssetsM577 *a)
{
    for(unsigned i=0;i<5;i++){
        T64VReadyRectM577 q=a->dim[i];
        if(q.x0>=q.x1||q.y0>=q.y1||q.x1>320||q.y1>240)return -1;
    }
    for(unsigned i=0;i<a->region_count;i++){
        T64VReadyRegionM577 q=a->regions[i];
        if(!q.w||!q.h||q.x+q.w>320||q.y+q.h>240||q.sx+q.w>q.atlas_w||
           (uint64_t)q.offset+(uint64_t)(q.sy+q.h-1)*q.atlas_w+q.sx+q.w>a->pixel_count)return -1;
    }
    return 0;
}
int t64v_ready_overlay_m604(const T64VReadyAssetsM577 *a,const T64VReadyKeyM577 *k,
    uint32_t *scratch,size_t count)
{
    const T64VBoardBuffer r[]={{a,sizeof(*a)},{k,sizeof(*k)},{scratch,T64V_ORIGINAL_MENU_PIXELS*4U}};
    if(count<T64V_ORIGINAL_MENU_PIXELS||!t64v_board_buffers_disjoint(r,3)||
       !a->ready||a->region_count!=T64V_READY_REGIONS_M577||a->pixel_count!=T64V_READY_PIXELS_M577||
       k->selection>5||k->mask!=(31U^(1U<<(k->selection<4?k->selection:4))))return -1;
    if(ready_geometry(a))return -1;
    dim_rect(scratch,(T64VReadyRectM577){0,20,320,60},a->dim_rgba&255U);
    for(unsigned i=0;i<a->region_count;i++){
        T64VReadyRegionM577 q=a->regions[i];
        for(unsigned y=0;y<q.h;y++)for(unsigned x=0;x<q.w;x++){
            uint32_t c=a->pixels[q.offset+(q.sy+y)*q.atlas_w+q.sx+x];
            if(c>>24)scratch[(q.y+y)*320+q.x+x]=c;
        }
    }
    for(unsigned i=0;i<5;i++)if(k->mask&(1U<<i))dim_rect(scratch,a->dim[i],a->dim_rgba&255U);
    return 0;
}
int t64v_ready_surface_m577(const T64VReadyAssetsM577 *a,const T64VReadyKeyM577 *k,
    uint32_t bg,uint32_t *scratch,uint32_t *pixels,size_t count,T64VReadyCacheM577 *cache)
{
    size_t bytes=T64V_ORIGINAL_MENU_PIXELS*sizeof(*pixels);
    if(count<T64V_ORIGINAL_MENU_PIXELS)return -1;
    const T64VBoardBuffer r[]={{a,sizeof(*a)},{k,sizeof(*k)},{scratch,bytes},{pixels,bytes},{cache,sizeof(*cache)}};
    if(!t64v_board_buffers_disjoint(r,5)||!a->ready||a->region_count!=T64V_READY_REGIONS_M577||
       a->pixel_count!=T64V_READY_PIXELS_M577||k->selection>5||k->mask!=(31U^(1U<<(k->selection<4?k->selection:4)))||
       (bg>>24)!=255U||cache->ready>1)return -1;
    if(cache->ready&&cache->background==bg&&cache->key.mask==k->mask)return 1;
    if(ready_geometry(a))return -1;
    for(unsigned i=0;i<T64V_ORIGINAL_MENU_PIXELS;i++)scratch[i]=bg;
    if(t64v_ready_overlay_m604(a,k,scratch,count))return -1;
    memcpy(pixels,scratch,bytes);*cache=(T64VReadyCacheM577){.key=*k,.background=bg,.ready=1};return 0;
}
