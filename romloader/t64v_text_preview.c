#include "t64v_text_preview.h"
#include "alternate_text_layout.h"
#include "alternate_glyph_framebuffer.h"
#include <limits.h>
#include <stdint.h>
#include <string.h>
#define ROM_BIAS UINT32_C(0x7ffff400)
static const uint32_t label_pcs[T64V_TEXT_PREVIEW_LABELS]={
    UINT32_C(0x8004b1f4),UINT32_C(0x8004b204),
    UINT32_C(0x8004b210),UINT32_C(0x8004b218),
    UINT32_C(0x8004b224),UINT32_C(0x8004b230)
};
int t64v_text_preview_load(T64VRom *rom,T64VTextPreview *out)
{
    T64VTextPreview tmp={0};
    unsigned i;
    if(out==NULL)return -1;
    out->ready=0;
    if(rom==NULL || !rom->fully_verified)return -1;
    if(t64v_rom_read(rom,UINT32_C(0x80046910)-ROM_BIAS,
        tmp.selectors,sizeof(tmp.selectors))!=T64V_ROM_OK ||
       t64v_rom_read(rom,UINT32_C(0x80046990)-ROM_BIAS,
        tmp.widths,sizeof(tmp.widths))!=T64V_ROM_OK)return -1;
    for(i=0;i<T64V_TEXT_PREVIEW_LABELS;++i) {
        unsigned j;
        if(t64v_rom_read(rom,label_pcs[i]-ROM_BIAS,tmp.labels[i],
            sizeof(tmp.labels[i]))!=T64V_ROM_OK)return -1;
        for(j=0;j<T64V_TEXT_PREVIEW_LABEL_CAPACITY;++j) {
            uint8_t c=tmp.labels[i][j];
            if(c==0U)break;
            if(c<32U || c>126U || tmp.selectors[c]>=40U)return -1;
        }
        if(j==0U || j==T64V_TEXT_PREVIEW_LABEL_CAPACITY)return -1;
        tmp.lengths[i]=j;
    }
    tmp.ready=1;
    *out=tmp;
    return 0;
}
int t64v_text_preview_draw(const T64VTextPreview *preview,
    unsigned label,const uint8_t *glyphs,size_t glyph_bytes,
    uint32_t *framebuffer,size_t framebuffer_pixels,
    unsigned width,unsigned height,unsigned stride,
    int x,int y,uint32_t spacing,uint32_t alignment)
{
    T64VAlternateTextLayout l;
    size_t i;
    int64_t dx;
    if(preview==NULL || !preview->ready || label>=T64V_TEXT_PREVIEW_LABELS ||
       glyphs==NULL || glyph_bytes<40960U || framebuffer==NULL ||
       preview->lengths[label]==0U ||
       preview->lengths[label]>=T64V_TEXT_PREVIEW_LABEL_CAPACITY ||
       preview->labels[label][preview->lengths[label]]!=0U ||
       width==0U || height==0U || stride<width ||
       (size_t)stride>framebuffer_pixels/height)return -1;
    if(t64v_alternate_text_layout(preview->labels[label],
        preview->lengths[label]+1U,preview->selectors,
        sizeof(preview->selectors),preview->widths,sizeof(preview->widths),
        (uint32_t)x,(uint32_t)y,spacing,alignment,&l)!=0)return -1;
    /* Check the entire string before writing any pixels. */
    for(i=0;i<preview->lengths[label];++i) {
        uint8_t code=preview->labels[label][i];
        if(code>=128U || preview->selectors[code]>=40U)return -1;
    }
    dx=(int64_t)(int32_t)l.start_x_quarters;
    /* Quarter units; source-defined original alignment/advance. */
    for(i=0;i<preview->lengths[label];++i) {
        unsigned glyph=preview->selectors[preview->labels[label][i]];
        if(glyph!=0U && dx>=INT_MIN*4LL && dx<=INT_MAX*4LL) {
            int xx=(int)(dx/4LL);
            if(t64v_alternate_glyph_framebuffer_draw(glyphs,glyph_bytes,
                glyph-1U,framebuffer,framebuffer_pixels,
                width,height,stride,xx,y)!=0)return -1;
        }
        dx+=((int64_t)preview->widths[glyph]+(int64_t)spacing)*4LL;
    }
    return 0;
}
