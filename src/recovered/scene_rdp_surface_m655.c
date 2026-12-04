#include "scene_rdp_surface_m655.h"
#include "../../romloader/t64v_board_buffers_internal.h"
#include <stdlib.h>
#include <string.h>
static int signed16(unsigned v){v&=65535U;return v<32768U?(int)v:(int)v-65536;}
static int coord12(unsigned v){v&=4095U;return v<2048U?(int)v:(int)v-4096;}
static unsigned mul(unsigned a,unsigned b){return (a*b+127U)/255U;}
static int shade(const T64VRdpRectM651 *q,unsigned cycle,uint32_t tex,uint32_t *color)
{
    if(cycle==2U||(q->combine_op==0xfcffffffU&&q->combine_arg==0xfffcf279U)){
        *color=tex;return 0;
    }
    if(!((q->combine_op==0xfc119623U&&q->combine_arg==0xff2fffffU)||
         (q->combine_op==0xfc11fe23U&&q->combine_arg==0xfffff7fbU)))return -1;
    uint32_t c=0;
    for(unsigned i=0;i<3;i++)c|=mul((tex>>(8*i))&255U,(q->primitive_rgba>>(24-8*i))&255U)<<(8*i);
    unsigned a=q->primitive_rgba&255U;
    if(q->combine_op==0xfc119623U)a=mul(a,tex>>24);
    *color=c|(a<<24);return 0;
}
static uint32_t blend(uint32_t bg,uint32_t fg)
{
    unsigned a=fg>>24;if(a==255U)return fg;
    uint32_t c=0xff000000U;
    for(unsigned i=0;i<3;i++)c|=((((fg>>(8*i))&255U)*a+((bg>>(8*i))&255U)*(255U-a)+127U)/255U)<<(8*i);
    return c;
}
#if (defined(__ARM_NEON) || defined(__SSE2__)) && (defined(__GNUC__) || defined(__clang__)) && \
    defined(__BYTE_ORDER__) && __BYTE_ORDER__ == __ORDER_LITTLE_ENDIAN__
#define T64V_VECTOR_SOLID_BLEND 1
typedef uint16_t T64VSolidBlendChannels __attribute__((vector_size(16)));
#endif

#ifdef T64V_QUARTER_BLEND_M909
#if defined(__ARM_NEON) && defined(T64V_VECTOR_SOLID_BLEND) && !defined(T64V_QUARTER_SCALAR_M909)
#include <arm_neon.h>
#endif
/* For black at alpha 191, inverse=64:
 * floor((64*v+127)/255) == floor((v+2)/4) for v in [0,255].
 * Split the rounded shift into quotient and bit 1 to avoid byte carries.
 * All three output color channels follow the same rule. Destination
 * alpha is discarded, as in the general nonzero-alpha blend. */
static void draw_quarter_black_m909(uint32_t *pixels,int left,int top,int right,int bottom)
{
    for(int y=top;y<bottom;y++){
        uint32_t *row=pixels+y*320;int x=left;
#if defined(T64V_VECTOR_SOLID_BLEND) && !defined(T64V_QUARTER_SCALAR_M909)
        for(;x+4<=right;x+=4){
#if defined(__ARM_NEON)
            uint8x16_t source;
            memcpy(&source,row+x,sizeof source);
            uint8x16_t result=vrshrq_n_u8(source,2);
            const uint32x4_t opaque=vdupq_n_u32(0xff000000U);
            result=vorrq_u8(result,vreinterpretq_u8_u32(opaque));
#else
            T64VSolidBlendChannels source;
            memcpy(&source,row+x,sizeof source);
            const T64VSolidBlendChannels opaque={0,0xff00,0,0xff00,0,0xff00,0,0xff00};
            T64VSolidBlendChannels result=(((source>>2)&0x3f3fU)+((source>>1)&0x0101U))|opaque;
#endif
            memcpy(row+x,&result,sizeof result);
        }
#endif
        for(;x<right;x++){
            uint32_t source=row[x];
            row[x]=0xff000000U|(((source>>2)&0x003f3f3fU)+((source>>1)&0x00010101U));
        }
    }
}
#endif

/* A zero texture step on both axes samples one texel across the rectangle.
 * The source playfield panels use this for translucent fills over the backdrop. */
static void draw_solid(uint32_t *pixels, int left, int top, int right, int bottom,
    uint32_t color, T64VRdpSurfaceReportM655 *report)
{
    uint32_t area = (uint32_t)((right - left) * (bottom - top));
    unsigned alpha = color >> 24;
    report->rectangles++;
    if (!alpha) {
        report->transparent += area;
        return;
    }
    report->pixels += area;
    if (alpha == 255U) {
        for (int y = top; y < bottom; y++)
            for (int x = left; x < right; x++)
                pixels[y * 320 + x] = color;
        return;
    }

#ifdef T64V_QUARTER_BLEND_M909
    if(color==0xbf000000U){
        draw_quarter_black_m909(pixels,left,top,right,bottom);
        return;
    }
#endif
    /* Each 16-bit lane holds one channel and cannot carry into the next.
     * For a channel sum s <= 65025, (s+127)/255 is exactly
     * ((s+128) + ((s+128)>>8))>>8. */
    const uint32_t lanes = 0x00ff00ffU;
    const unsigned inverse = 255U - alpha;
    const uint32_t rb_base = (color & lanes) * alpha + 0x00800080U;
    const uint32_t g_base = ((color >> 8) & 255U) * alpha + 128U;
#ifdef T64V_VECTOR_SOLID_BLEND
    /* In little-endian ABGR, the low bytes of the 16-bit lanes hold
     * red and blue. The high bytes hold green and destination alpha. */
    const uint16_t red = (uint16_t)rb_base;
    const uint16_t blue = (uint16_t)(rb_base >> 16);
    const T64VSolidBlendChannels rb_bias = { red, blue, red, blue, red, blue, red, blue };
    const T64VSolidBlendChannels g_bias = { g_base, 0, g_base, 0, g_base, 0, g_base, 0 };
    const T64VSolidBlendChannels opaque = { 0, 0xff00, 0, 0xff00, 0, 0xff00, 0, 0xff00 };
#endif
    for (int y = top; y < bottom; y++) {
        uint32_t *row = pixels + y * 320;
        int x = left;
#ifdef T64V_VECTOR_SOLID_BLEND
        for (; x + 4 <= right; x += 4) {
            T64VSolidBlendChannels source;
            memcpy(&source, row + x, sizeof(source));
            T64VSolidBlendChannels rb = (source & 255U) * (uint16_t)inverse + rb_bias;
            T64VSolidBlendChannels g = (source >> 8) * (uint16_t)inverse + g_bias;
            rb = (rb + (rb >> 8)) >> 8;
            g = (g + (g >> 8)) & 0xff00U;
            const T64VSolidBlendChannels result = rb | g | opaque;
            memcpy(row + x, &result, sizeof(result));
        }
#endif
        for (; x < right; x++) {
            uint32_t bg = row[x];
            uint32_t rb = (bg & lanes) * inverse + rb_base;
            uint32_t g = ((bg >> 8) & 255U) * inverse + g_base;
            rb = ((rb + ((rb >> 8) & lanes)) >> 8) & lanes;
            g = (g + (g >> 8)) & 0xff00U;
            row[x] = 0xff000000U | rb | g;
        }
    }
}
static int32_t floor_div(int64_t n,int d){return (int32_t)(n>=0?n/d:-1-(-(n+1))/d);}
/* For a 1:1 copy, tile addressing is the identity until an axis reaches
 * a clamp, wrap or mirror boundary. Other mappings use the general sampler. */
static int linear_span(int first, int length, unsigned extent, unsigned mask)
{
    if (first < 0) return 0;
    unsigned end = (unsigned)(first + length);
    return end <= extent && (!mask || end <= (1U << mask));
}
#define VIEW_CACHE_M664 T64V_VIEW_CACHE_CAP_M669
typedef T64VRdpViewEntryM669 Entry;
typedef T64VRdpViewCacheM669 Cache;
#ifdef T64V_RASTER_WORK_M908
#define WORK_ARG ,T64VRasterWorkM908 *work
#define WORK_PASS ,work
#define WORK_NONE ,NULL
#define RECORD_PATH(kind,n) do{if(work){work->rectangles[kind]++;work->area[kind]+=(n);}}while(0)
typedef struct {
    int (*read)(void *,uint32_t,void *,size_t);
    void *ctx;
    T64VRasterWorkM908 *work;
} ProfileReaderM908;
static int profile_read_m908(void *ctx,uint32_t addr,void *out,size_t n)
{
    ProfileReaderM908 *p=ctx;
    p->work->reads++;p->work->requested_bytes+=n;
    int rc=p->read(p->ctx,addr,out,n);
    if(rc)p->work->refused_reads++;
    else p->work->accepted_bytes+=n;
    return rc;
}
#else
#define WORK_ARG
#define WORK_PASS
#define WORK_NONE
#define RECORD_PATH(kind,n) ((void)0)
#endif


enum { OPAQUE_UNCHECKED, OPAQUE_READY, OPAQUE_FALLBACK };

/* Convert a small, fully opaque RGBA16 view at most once while it is
 * cached. Use the raw view for large or partly transparent textures. */
static const uint32_t *opaque_rgba(Entry *entry)
{
    const T64VRdpViewM654 *view = &entry->view;
    if (entry->opaque_state == OPAQUE_UNCHECKED) {
        entry->opaque_state = OPAQUE_FALLBACK;
        if (view->width * view->height > T64V_SMALL_RGBA_PIXELS_M760)
            return NULL;
        uint32_t *out = entry->opaque_rgba;
        for (unsigned y = 0; y < view->height; y++) {
            const uint8_t *texel = view->data + y * view->stride;
            for (unsigned x = 0; x < view->width; x++, texel += 2) {
                if (!(texel[1] & 1U)) return NULL;
                *out++ = t64v_rdp_decode_rgba16_m750(texel);
            }
        }
        entry->opaque_state = OPAQUE_READY;
    }
    return entry->opaque_state == OPAQUE_READY ? entry->opaque_rgba : NULL;
}

static void copy_rgba16(Entry *entry, int sx, int sy,
    uint32_t *pixels, int left, int top, int width, int height, T64VRdpSurfaceReportM655 *report WORK_ARG)
{
    const T64VRdpViewM654 *view = &entry->view;
    const uint32_t *opaque = opaque_rgba(entry);
    unsigned area = (unsigned)(width * height);
    if (opaque) {
        RECORD_PATH(T64V_RASTER_LINEAR_OPAQUE_M908,area);
        opaque += sy * view->width + sx;
        uint32_t *dest = pixels + top * 320 + left;
        if (width == 8) {
            for (int y = 0; y < height; y++)
                memcpy(dest + y * 320, opaque + y * view->width, 8 * sizeof(*opaque));
        } else {
            size_t row_bytes = (size_t)width * sizeof(*opaque);
            for (int y = 0; y < height; y++)
                memcpy(dest + y * 320, opaque + y * view->width, row_bytes);
        }
        report->rectangles++;
        report->pixels += area;
        return;
    }
    RECORD_PATH(T64V_RASTER_LINEAR_MASKED_M908,area);
    uint32_t drawn = 0;
    for (int y = 0; y < height; y++) {
        const uint8_t *source = view->data + (sy + y) * view->stride + 2 * sx;
        uint32_t *dest = pixels + (top + y) * 320 + left;
        for (int x = 0; x < width; x++, source += 2) {
            if (!(source[1] & 1U)) continue;
            dest[x] = t64v_rdp_decode_rgba16_m750(source);
            drawn++;
        }
    }
    report->rectangles++;
    report->pixels += drawn;
    report->transparent += area - drawn;
}
/* The mapped axes and loaded view already bound the texture row. An index
 * can still exceed the number of colors in a short palette. */
static inline const uint8_t *mapped_texel(const T64VRdpViewM654 *view,
    const uint8_t *row, unsigned x)
{
    if (view->format != 2) return row + 2U * x;
    unsigned index = row[x];
    if (index >= view->palette_bytes / 2U) return NULL;
    return view->palette + 2U * index;
}
/* In these modes RGBA5551 supplies both the final color and its one-bit
 * coverage. A transparent sample leaves every destination channel intact. */
static int copy_mapped(const T64VRdpViewM654 *view, const uint16_t *xs, const uint16_t *ys,
    uint32_t *pixels, int left, int top, int right, int bottom, T64VRdpSurfaceReportM655 *report)
{
    uint32_t drawn = 0;
    for (int y = top; y < bottom; y++) {
        const uint8_t *row = view->data + ys[y] * view->stride;
        uint32_t *dest = pixels + y * 320;
        for (int x = left; x < right; x++) {
            const uint8_t *texel = mapped_texel(view, row, xs[x]);
            if (!texel) return -1;
            if (!(texel[1] & 1U)) continue;
            dest[x] = t64v_rdp_decode_rgba16_m750(texel);
            drawn++;
        }
    }
    report->rectangles++;
    report->pixels += drawn;
    report->transparent += (uint32_t)((right - left) * (bottom - top)) - drawn;
    return 0;
}
static int matches(const T64VRdpRectM651 *a,const T64VRdpRectM651 *b)
{
    return a->tile_op==b->tile_op&&a->tile_arg==b->tile_arg&&a->size_op==b->size_op&&
        a->size_arg==b->size_arg&&a->mode_high==b->mode_high&&
        !memcmp(&a->texture,&b->texture,sizeof(a->texture))&&!memcmp(&a->palette,&b->palette,sizeof(a->palette));
}
static Entry *get_view(Cache *c,const T64VRdpRectM651 *q,
    int (*read)(void *,uint32_t,void *,size_t),void *ctx WORK_ARG)
{
    for(unsigned i=0;i<VIEW_CACHE_M664;i++){
        Entry *e=&c->entries[i];
#ifdef T64V_RASTER_WORK_M908
        if(work&&e->valid)work->view_probes++;
#endif
        if(e->valid&&matches(q,&e->key)){
#ifdef T64V_RASTER_WORK_M908
            if(work)work->view_hits++;
#endif
            c->report.hits++;return e;
        }
    }
    Entry *e=&c->entries[c->next];
#ifdef T64V_RASTER_WORK_M908
    ProfileReaderM908 counted={read,ctx,work};
    if(work){read=profile_read_m908;ctx=&counted;}
#endif
#ifdef T64V_STAGED_VIEW_M907
    /* Failure aborts the surface, and all cache entries are invalidated
     * at its next invocation. Do not expose partially loaded bytes. */
    e->valid=0;
    if(t64v_rdp_view_staged_m907(q,read,ctx,&e->view))return NULL;
#else
    if(t64v_rdp_view_m654(q,read,ctx,&e->view))return NULL;
#endif
#ifdef T64V_RASTER_WORK_M908
    if(work){
        work->view_misses++;
        if(e->view.format==0)work->rgba_loads++;else work->ci_loads++;
        work->texture_bytes+=e->view.bytes;work->palette_bytes+=e->view.palette_bytes;
    }
#endif
    e->key=*q;e->valid=1;e->opaque_state=OPAQUE_UNCHECKED;
    c->next=(c->next+1U)%VIEW_CACHE_M664;c->report.misses++;
    return e;
}
static int draw(const T64VRdpRectM651 *q,int (*read)(void *,uint32_t,void *,size_t),void *ctx,
    uint32_t *pixels,T64VRdpSurfaceReportM655 *r,Cache *cache WORK_ARG)
{
    unsigned cycle=(q->mode_high>>20)&3U;
    if(cycle!=0&&cycle!=2)return -1;
    if(q->rectangle[0]>>24!=0xe4U||q->rectangle[2]!=0xb4000000U||q->rectangle[4]!=0xb3000000U)return -1;
    int l=coord12(q->rectangle[1]>>12),t=coord12(q->rectangle[1]);
    int right=coord12(q->rectangle[0]>>12),bottom=coord12(q->rectangle[0]);
    /* Source integer screen coordinates (10.2); copy cycle includes
       bottom/right pixel. General fractional coverage is not modeled. */
    if((l|t|right|bottom)&3)return -1;
    l/=4;t/=4;right=right/4+(cycle==2);bottom=bottom/4+(cycle==2);
    if(right<=l||bottom<=t||l>=320||t>=240||right<=0||bottom<=0){
#ifdef T64V_RASTER_WORK_M908
        if(work)work->clipped++;
#endif
        return 0;
    }
    T64VRdpViewM654 local;
    Entry *entry = NULL;
    if (cache) {
        entry = get_view(cache,q,read,ctx WORK_PASS);
        if (!entry) return -1;
    } else if (t64v_rdp_view_m654(q,read,ctx,&local)) {
        return -1;
    }
    const T64VRdpViewM654 *view = entry ? &entry->view : &local;
    int sx=signed16(q->rectangle[3]>>16),sy=signed16(q->rectangle[3]);
    int ds=signed16(q->rectangle[5]>>16),dt=signed16(q->rectangle[5]);
    int x0=l<0?0:l,y0=t<0?0:t,x1=right>320?320:right,y1=bottom>240?240:bottom;
    if (cache && ds == 0 && dt == 0) {
        uint32_t texel, color;
        if (t64v_rdp_texel_m654(view, sx, sy, &texel) || shade(q, cycle, texel, &color))
            return -1;
        RECORD_PATH(!(color>>24)?T64V_RASTER_SOLID_ZERO_M908:
            (color>>24)==255?T64V_RASTER_SOLID_OPAQUE_M908:T64V_RASTER_SOLID_BLEND_M908,
            (uint64_t)(x1-x0)*(y1-y0));
#ifdef T64V_RASTER_WORK_M908
        if(work&&(color>>24)>0&&(color>>24)<255){
            uint64_t area=(uint64_t)(x1-x0)*(y1-y0),alpha=color>>24;
            unsigned rgb=color&0xffffffU,red=rgb&255U;
            if(!rgb){
                work->blend_black_area+=area;
                if(alpha==191U)work->blend_quarter_black_area+=area;
            }
            else if(rgb==red*0x010101U)work->blend_gray_area+=area;
            else work->blend_color_area+=area;
            if(!work->blend_alpha_min||alpha<work->blend_alpha_min)work->blend_alpha_min=alpha;
            if(alpha>work->blend_alpha_max)work->blend_alpha_max=alpha;
        }
#endif
        draw_solid(pixels, x0, y0, x1, y1, color, r);
        return 0;
    }
    if (cache && cycle == 2 && view->format == 0 && ds == 4096 && dt == 1024 &&
        !(view->tile_arg & (15U | (15U << 10)))) {
        int width = x1 - x0, height = y1 - y0;
        int tx = floor_div(sx, 32) + x0 - l - (int)view->origin_s;
        int ty = floor_div(sy, 32) + y0 - t - (int)view->origin_t;
        if (linear_span(tx, width, view->width, (view->tile_arg >> 4) & 15U) &&
            linear_span(ty, height, view->height, (view->tile_arg >> 14) & 15U)) {
            copy_rgba16(entry, tx, ty, pixels, x0, y0, width, height, r WORK_PASS);
            return 0;
        }
    }
    uint16_t xs[320],ys[240];
    if(cache){
#ifdef T64V_RASTER_WORK_M908
        if(work)work->axis_samples+=(uint64_t)(x1-x0)+(y1-y0);
#endif
        for(int x=x0;x<x1;x++){
            int32_t s=sx+floor_div((int64_t)(x-l)*ds,cycle==2?128:32);
            if(t64v_rdp_axis_m665(view,0,s,&xs[x]))return -1;
        }
        for(int y=y0;y<y1;y++){
            int32_t tt=sy+floor_div((int64_t)(y-t)*dt,32);
            if(t64v_rdp_axis_m665(view,1,tt,&ys[y]))return -1;
        }
    }
    if (cache && (cycle == 2U ||
        (q->combine_op == 0xfcffffffU && q->combine_arg == 0xfffcf279U) ||
        (q->combine_op == 0xfc119623U && q->combine_arg == 0xff2fffffU &&
         q->primitive_rgba == 0xffffffffU))){
        RECORD_PATH(view->format==2?T64V_RASTER_MAPPED_CI_M908:T64V_RASTER_MAPPED_RGBA_M908,
            (uint64_t)(x1-x0)*(y1-y0));
        return copy_mapped(view, xs, ys, pixels, x0, y0, x1, y1, r);
    }
    RECORD_PATH(view->format==2?T64V_RASTER_SHADE_CI_M908:T64V_RASTER_SHADE_RGBA_M908,
        (uint64_t)(x1-x0)*(y1-y0));
    for(int y=y0;y<y1;y++){
        const uint8_t *source=cache?view->data+ys[y]*view->stride:NULL;
        uint32_t *dest=pixels+y*320;
        for(int x=x0;x<x1;x++){
            uint32_t tex,fg;
            if(source){
                const uint8_t *sample=mapped_texel(view,source,xs[x]);
                if(!sample)return -1;
                tex=t64v_rdp_decode_rgba16_m750(sample);
            }else{
                int32_t s=sx+floor_div((int64_t)(x-l)*ds,cycle==2?128:32);
                int32_t tt=sy+floor_div((int64_t)(y-t)*dt,32);
                if(t64v_rdp_texel_m654(view,s,tt,&tex))return -1;
            }
            if(shade(q,cycle,tex,&fg))return -1;
            if(!(fg>>24)){r->transparent++;continue;}
            dest[x]=blend(dest[x],fg);r->pixels++;
        }
    }
    r->rectangles++;return 0;
}
static int surface(const T64VRdpRectM651 *q,size_t n,
    int (*read)(void *,uint32_t,void *,size_t),void *ctx,uint32_t *pixels,size_t count,T64VRdpSurfaceReportM655 *report,T64VRdpCacheReportM664 *stats,int disposable,Cache *workspace
#ifdef T64V_RASTER_WORK_M908
    ,T64VRasterWorkM908 *result
#endif
    )
{
    if(!read||count<76800||n>16384U)return -1;
    const T64VBoardBuffer rr[]={{q,n*sizeof(*q)},{pixels,76800U*4},{report,sizeof(*report)},{stats,stats?sizeof(*stats):0},{workspace,workspace?sizeof(*workspace):0}};
    if(!t64v_board_buffers_disjoint(rr,5))return -1;
#ifdef T64V_RASTER_WORK_M908
    T64VRasterWorkM908 receipt={0},*work=result?&receipt:NULL;
    if(result){
        if(!workspace||!stats)return -1;
        for(unsigned i=0;i<5;i++){
            const T64VBoardBuffer pair[]={rr[i],{result,sizeof(*result)}};
            if(!t64v_board_buffers_disjoint(pair,2))return -1;
        }
    }
#endif
    uint32_t *stage=disposable?pixels:malloc(76800U*4);if(!stage)return -1;
    Cache *cache=workspace?workspace:stats?malloc(sizeof(*cache)):NULL;
    if(cache){
        cache->next=0;cache->report=(T64VRdpCacheReportM664){0};
        for(unsigned i=0;i<VIEW_CACHE_M664;i++)cache->entries[i].valid=0;
    }
    if(stats&&!cache){if(!disposable)free(stage);return -1;}
    if(!disposable)memcpy(stage,pixels,76800U*4);
    T64VRdpSurfaceReportM655 r={0};int rc=-1;
    for(size_t i=0;i<n;i++)if(draw(q+i,read,ctx,stage,&r,cache WORK_PASS))goto done;
    if(!disposable)memcpy(pixels,stage,76800U*4);
    *report=r;if(stats)*stats=cache->report;rc=0;
#ifdef T64V_RASTER_WORK_M908
    if(result)*result=receipt;
#endif
done:if(!workspace)free(cache);if(!disposable)free(stage);return rc;
}

int t64v_rdp_surface_m655(const T64VRdpRectM651 *q,size_t n,
    int (*read)(void *,uint32_t,void *,size_t),void *ctx,uint32_t *pixels,size_t count,T64VRdpSurfaceReportM655 *report)
{
    return surface(q,n,read,ctx,pixels,count,report,NULL,0,NULL WORK_NONE);
}
int t64v_rdp_surface_cached_m664(const T64VRdpRectM651 *q,size_t n,
    int (*read)(void *,uint32_t,void *,size_t),void *ctx,uint32_t *pixels,size_t count,
    T64VRdpSurfaceReportM655 *report,T64VRdpCacheReportM664 *stats)
{
    if(!stats)return -1;
    return surface(q,n,read,ctx,pixels,count,report,stats,0,NULL WORK_NONE);
}

int t64v_rdp_surface_scratch_m666(const T64VRdpRectM651 *q,size_t n,
    int (*read)(void *,uint32_t,void *,size_t),void *ctx,uint32_t *pixels,size_t count,
    T64VRdpSurfaceReportM655 *report,T64VRdpCacheReportM664 *stats)
{
    if(!stats)return -1;
    return surface(q,n,read,ctx,pixels,count,report,stats,1,NULL WORK_NONE);
}

int t64v_rdp_surface_workspace_m669(const T64VRdpRectM651 *q,size_t n,
    int (*read)(void *,uint32_t,void *,size_t),void *ctx,uint32_t *pixels,size_t count,
    T64VRdpSurfaceReportM655 *report,T64VRdpCacheReportM664 *stats,T64VRdpViewCacheM669 *workspace)
{
    if(!stats||!workspace)return -1;
    return surface(q,n,read,ctx,pixels,count,report,stats,1,workspace WORK_NONE);
}

#ifdef T64V_RASTER_WORK_M908
int t64v_rdp_surface_profiled_m908(const T64VRdpRectM651 *q,size_t n,
    int (*read)(void *,uint32_t,void *,size_t),void *ctx,uint32_t *pixels,size_t count,
    T64VRdpSurfaceReportM655 *report,T64VRdpCacheReportM664 *stats,T64VRdpViewCacheM669 *workspace,
    T64VRasterWorkM908 *result)
{
    if(!workspace||!stats||!result)return -1;
    return surface(q,n,read,ctx,pixels,count,report,stats,1,workspace,result);
}
#endif
