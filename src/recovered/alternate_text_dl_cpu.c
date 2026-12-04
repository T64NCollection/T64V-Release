#include "alternate_text_dl_cpu.h"
#include "alternate_text_pipeline.h"
#include <stdint.h>
#include <limits.h>

#define TEXT_MAX 63U
#define PAIRS_MAX 512U
#define TILE_BYTES 40960U
#define TEXTURE_SYMBOL_BASE UINT32_C(0x80410000)

typedef struct {uint32_t address,word0,word1;} Pair;
typedef struct {Pair pairs[PAIRS_MAX];size_t size;int error;} PacketCapture;
typedef struct {
    unsigned selector,x,y,width,height,source_x,source_y;
} Rect;
static void capture(void *ctx,uint32_t address,uint32_t w0,uint32_t w1)
{
    PacketCapture *c=(PacketCapture*)ctx;
    if(c->size>=PAIRS_MAX || address!=(uint32_t)(c->size*8U)) {
        c->error=1;return;
    }
    c->pairs[c->size].address=address;
    c->pairs[c->size].word0=w0;
    c->pairs[c->size].word1=w1;
    c->size++;
}
static int draw_colored(
    const uint8_t *text,size_t text_bytes,
    const uint8_t *selectors,size_t selector_bytes,
    const uint8_t *widths,size_t width_bytes,
    const uint8_t *glyph_rgba8888,size_t glyph_bytes,
    uint32_t *framebuffer,size_t framebuffer_pixels,
    unsigned screen_width,unsigned screen_height,unsigned stride,
    uint32_t x,uint32_t y,uint32_t spacing,uint32_t alignment,
    uint32_t primary_rgba,size_t *out_dl_pairs,int blend)
{
    PacketCapture cap={0};
    Rect rects[TEXT_MAX];
    uint32_t handles[40]={0};
    T64VAlternateTextCommandState state={0};
    T64VAlternateTextLayout layout;
    size_t n=0,k=0,i;
    unsigned active_selector=0;
    int rc;
    if(text==NULL || selectors==NULL || widths==NULL ||
       glyph_rgba8888==NULL || framebuffer==NULL ||
       glyph_bytes<TILE_BYTES || screen_width==0 || screen_height==0 ||
       stride<screen_width ||
       (size_t)stride>framebuffer_pixels/screen_height ||
       framebuffer_pixels>SIZE_MAX/sizeof(uint32_t))return -1;
    {
        uintptr_t a=(uintptr_t)glyph_rgba8888,b=(uintptr_t)framebuffer;
        size_t out_bytes=framebuffer_pixels*sizeof(uint32_t);
        if((a<=b && b-a<TILE_BYTES) || (b<a && a-b<out_bytes))return -1;
    }
    while(n<text_bytes && text[n]!=0U) {
        if(n>=TEXT_MAX)return -1;
        n++;
    }
    if(n==text_bytes)return -1;
    for(i=1;i<40U;++i)handles[i]=TEXTURE_SYMBOL_BASE+(uint32_t)i*56U;
    state.color_pending=1U;
    rc=t64v_alternate_text_pipeline(text,n+1U,
        selectors,selector_bytes,widths,width_bytes,
        handles,40U,x,y,spacing,alignment,primary_rgba,
        &state,&layout,capture,&cap);
    if(rc!=0 || cap.error || state.cursor!=cap.size*8U)return -1;
    for(i=0;i<cap.size;++i) {
        const Pair *p=cap.pairs+i;
        uint32_t w0=p->word0,w1=p->word1;
        if(w0==UINT32_C(0xe7000000) && w1==0U)continue;
        if(w0==UINT32_C(0xfa000000) && w1==primary_rgba)continue;
        if(w0==UINT32_C(0x06000000)) {
            unsigned sel;
            for(sel=1;sel<40U;++sel)if(w1==handles[sel])break;
            if(sel>=40U)return -1;
            active_selector=sel;
            continue;
        }
        if((w0 & UINT32_C(0xff000000))==UINT32_C(0xe4000000)) {
            const Pair *half1,*half2;
            unsigned x0,x1,y0,y1,s,t;
            if(i+2U>=cap.size || active_selector==0U || k>=TEXT_MAX)
                return -1;
            half1=cap.pairs+i+1U;half2=cap.pairs+i+2U;
            if(half1->word0!=UINT32_C(0xb4000000) ||
               half2->word0!=UINT32_C(0xb3000000) ||
               half2->word1!=UINT32_C(0x04000400))return -1;
            x1=(w0>>12)&4095U;y1=w0&4095U;
            x0=(w1>>12)&4095U;y0=w1&4095U;
            s=(half1->word1>>16)&65535U;
            t=half1->word1&65535U;
            /* RDP screen coordinates: U10.2; texture S/T: S10.5.
             * Derivatives 0x400 have 10 fractional bits => 1 texel/pixel. */
            if((x0|x1|y0|y1)&3U || x1<x0 || y1<y0 ||
               (s|t)&31U || (x1-x0)>64U || (y1-y0)>64U ||
               (s>>5U)+(x1-x0)/4U>16U ||
               (t>>5U)+(y1-y0)/4U>16U)return -1;
            rects[k].selector=active_selector;
            rects[k].x=x0/4U;rects[k].y=y0/4U;
            rects[k].width=(x1-x0)/4U;
            rects[k].height=(y1-y0)/4U;
            rects[k].source_x=s>>5U;rects[k].source_y=t>>5U;
            ++k;i+=2U;
            continue;
        }
        return -1;
    }
    /* All commands, glyph bounds and source/target ranges are checked.
     * Only now render each packet to the caller-owned framebuffer. */
    for(i=0;i<k;++i) {
        const Rect *r=rects+i;
        const uint8_t *tile=glyph_rgba8888+
            (size_t)(r->selector-1U)*1024U;
        unsigned dy,dx;
        for(dy=0;dy<r->height;++dy) {
            size_t py=(size_t)r->y+dy;
            if(py>=screen_height)continue;
            for(dx=0;dx<r->width;++dx) {
                size_t px=(size_t)r->x+dx;
                size_t off;
                const uint8_t *pixel;
                if(px>=screen_width)continue;
                off=((size_t)(r->source_y+dy)*16U+
                     (r->source_x+dx))*4U;
                pixel=tile+off;
                if(pixel[3]==0U || (primary_rgba&255U)==0U)continue;
                /* Experimental CPU point-sampled MODULATEIA_PRIM:
                 * RGB texel × primitive channel / 255. No attempt to
                 * reproduce RDP blender, coverage, dither or alpha
                 * compositing; output is opaque after alpha gate. */
                uint32_t rgb=UINT32_C(0xff000000)|
                    (((uint32_t)pixel[2]*((primary_rgba>>8)&255U)/255U)<<16)|
                    (((uint32_t)pixel[1]*((primary_rgba>>16)&255U)/255U)<<8)|
                    ((uint32_t)pixel[0]*((primary_rgba>>24)&255U)/255U);
                if(blend && (primary_rgba&255U)!=255U){
                    uint32_t bg=framebuffer[py*stride+px],out=UINT32_C(0xff000000);
                    unsigned a=primary_rgba&255U;
                    for(unsigned channel=0;channel<3;channel++){
                        unsigned shift=8*channel;
                        unsigned fg=(rgb>>shift)&255U,b=(bg>>shift)&255U;
                        out|=((fg*a+b*(255U-a)+127U)/255U)<<shift;
                    }
                    rgb=out;
                }
                framebuffer[py*stride+px]=rgb;
            }
        }
    }
    if(out_dl_pairs!=NULL)*out_dl_pairs=cap.size;
    return 0;
}


int t64v_alternate_text_dl_cpu_draw_colored(
    const uint8_t *text,size_t text_bytes,const uint8_t *selectors,size_t selector_bytes,
    const uint8_t *widths,size_t width_bytes,const uint8_t *glyph_rgba8888,size_t glyph_bytes,
    uint32_t *framebuffer,size_t framebuffer_pixels,unsigned screen_width,unsigned screen_height,
    unsigned stride,uint32_t x,uint32_t y,uint32_t spacing,uint32_t alignment,
    uint32_t primary_rgba,size_t *out_dl_pairs)
{
    return draw_colored(text,text_bytes,selectors,selector_bytes,widths,width_bytes,
        glyph_rgba8888,glyph_bytes,framebuffer,framebuffer_pixels,screen_width,screen_height,
        stride,x,y,spacing,alignment,primary_rgba,out_dl_pairs,0);
}

/* Developer source-over for an opaque background. Same validated glyph
 * packets; primitive alpha is no longer discarded. Not RDP coverage. */
int t64v_alternate_text_dl_cpu_draw_blended_m566(
    const uint8_t *text,size_t text_bytes,const uint8_t *selectors,size_t selector_bytes,
    const uint8_t *widths,size_t width_bytes,const uint8_t *glyph_rgba8888,size_t glyph_bytes,
    uint32_t *framebuffer,size_t framebuffer_pixels,unsigned screen_width,unsigned screen_height,
    unsigned stride,uint32_t x,uint32_t y,uint32_t spacing,uint32_t alignment,
    uint32_t primary_rgba,size_t *out_dl_pairs)
{
    return draw_colored(text,text_bytes,selectors,selector_bytes,widths,width_bytes,
        glyph_rgba8888,glyph_bytes,framebuffer,framebuffer_pixels,screen_width,screen_height,
        stride,x,y,spacing,alignment,primary_rgba,out_dl_pairs,1);
}

int t64v_alternate_text_dl_cpu_draw(
    const uint8_t *text,size_t text_bytes,
    const uint8_t *selectors,size_t selector_bytes,
    const uint8_t *widths,size_t width_bytes,
    const uint8_t *glyph_rgba8888,size_t glyph_bytes,
    uint32_t *framebuffer,size_t framebuffer_pixels,
    unsigned screen_width,unsigned screen_height,unsigned stride,
    uint32_t x,uint32_t y,uint32_t spacing,uint32_t alignment,
    size_t *out_dl_pairs)
{
    return t64v_alternate_text_dl_cpu_draw_colored(
        text,text_bytes,selectors,selector_bytes,widths,width_bytes,
        glyph_rgba8888,glyph_bytes,framebuffer,framebuffer_pixels,
        screen_width,screen_height,stride,x,y,spacing,alignment,
        UINT32_C(0xffffffff),out_dl_pairs);
}
