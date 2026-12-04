#include "t64v_original_menu_scene_preview.h"
#include "alternate_text_dl_cpu.h"
#include <stdint.h>
#include <string.h>
#define BYTES (T64V_ORIGINAL_MENU_PIXELS*sizeof(uint32_t))
static const uint32_t source_labels[6]={
 UINT32_C(0x8004b1f4),UINT32_C(0x8004b204),
 UINT32_C(0x8004b210),UINT32_C(0x8004b218),
 UINT32_C(0x8004b224),UINT32_C(0x8004b230)
};
static int overlap(uintptr_t a,size_t an,uintptr_t b,size_t bn)
{
 return (a<=b && b-a<an)||(b<a && a-b<bn);
}
int t64v_original_menu_scene_preview_draw(
    const T64VTextPreview *texts,const T64VAtlasPreview *atlas,
    const T64VOriginalMenuGeometry *geometry,
    const T64VOriginalMenuStyle *style,
    uint16_t scene_halfword,int16_t initializer,int16_t parameter,
    uint32_t background,
    uint32_t *scratch,size_t scratch_pixels,
    uint32_t *framebuffer,size_t framebuffer_pixels,
    unsigned *out_scene_labels)
{
 T64VOriginalMenuColors colors;
 unsigned i;
 if(texts==NULL || !texts->ready || atlas==NULL || !atlas->ready ||
    geometry==NULL || style==NULL || !style->ready ||
    scratch==NULL || framebuffer==NULL ||
    scratch_pixels<T64V_ORIGINAL_MENU_PIXELS ||
    framebuffer_pixels<T64V_ORIGINAL_MENU_PIXELS ||
    out_scene_labels==NULL)return -1;
 /* Check actual accessed spans only; subtraction avoids uintptr overflow. */
 if(overlap((uintptr_t)scratch,BYTES,(uintptr_t)framebuffer,BYTES) ||
    overlap((uintptr_t)atlas->rgba8888,sizeof(atlas->rgba8888),
            (uintptr_t)scratch,BYTES) ||
    overlap((uintptr_t)atlas->rgba8888,sizeof(atlas->rgba8888),
            (uintptr_t)framebuffer,BYTES))return -1;
 if(t64v_original_menu_colors(style,scene_halfword,
      initializer,parameter,&colors)!=0)return -1;
 for(i=0;i<colors.count;++i) {
     const unsigned j=colors.first_label+i;
     if(j>=6U || geometry->labels[j].source_string_pc!=source_labels[j] ||
        texts->lengths[j]==0U ||
        texts->lengths[j]>=T64V_TEXT_PREVIEW_LABEL_CAPACITY ||
        texts->labels[j][texts->lengths[j]]!=0U ||
        geometry->labels[j].center_x!=160 ||
        geometry->labels[j].spacing!=1U ||
        geometry->labels[j].alignment!=2U)return -1;
 }
 for(i=0;i<T64V_ORIGINAL_MENU_PIXELS;++i)scratch[i]=background;
 for(i=0;i<colors.count;++i) {
     const unsigned j=colors.first_label+i;
     const T64VOriginalMenuTextPlacement *g=&geometry->labels[j];
     int rc=t64v_alternate_text_dl_cpu_draw_colored(
         texts->labels[j],texts->lengths[j]+1U,
         texts->selectors,sizeof(texts->selectors),
         texts->widths,sizeof(texts->widths),
         atlas->rgba8888,sizeof(atlas->rgba8888),
         scratch,T64V_ORIGINAL_MENU_PIXELS,
         T64V_ORIGINAL_MENU_W,T64V_ORIGINAL_MENU_H,
         T64V_ORIGINAL_MENU_W,
         (uint32_t)(int32_t)g->center_x,
         (uint32_t)(int32_t)g->original_y,
         g->spacing,g->alignment,colors.rgba[i],NULL);
     if(rc!=0)return -1;
 }
 memcpy(framebuffer,scratch,BYTES);
 *out_scene_labels=colors.count;
 return 0;
}
