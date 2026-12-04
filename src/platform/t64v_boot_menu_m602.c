#include "t64v_boot_menu_m602.h"
#include "../../romloader/t64v_board_buffers_internal.h"
#include "../recovered/alternate_text_dl_cpu.h"
#include "../recovered/marked_rows.h"
#include "../recovered/scene_rdp_view_m654.h"
#include <string.h>
static unsigned expand(unsigned n){return (n<<3)|(n>>2);}
static uint32_t opaque555(unsigned v)
{
    return 0xff000000U | (expand((v >> 1) & 31U) << 16) |
           (expand((v >> 6) & 31U) << 8) | expand(v >> 11);
}
void t64v_background_colors_m709(T64VBackgroundColorsM709 *colors)
{
    for (unsigned i = 0; i < 256; i++) {
        colors->high[i] = opaque555(i << 8);
        colors->low[i] = opaque555(i);
    }
}
/* Resolve the actual image bytes. The transition can overwrite its scratch
 * image repeatedly while keeping the same guest address. */
const uint8_t *t64v_boot_background_source_m724(const T64VBootServiceM596 *s)
{
    if(!s || !s->display_guest)return NULL;
    const T64VBootRenderM593 *g=&s->render;
    if(g->selector>1||!g->slot_address[0]||!g->slot_address[1]||
       g->slot_address[0]==g->slot_address[1]||
       (g->scratch_address&&(g->scratch_address==g->slot_address[0]||g->scratch_address==g->slot_address[1])))return NULL;
    const uint8_t *src=NULL;
    for(unsigned i=0;i<2;i++)if(s->display_guest==g->slot_address[i])src=g->slot[i];
    if(s->display_guest==g->scratch_address&&g->transition.gate.scratch==g->scratch_address&&g->transition.gate.busy)src=g->scratch;
    return src;
}
/* The caller has checked that the source and destination do not overlap.
 * Expand the pixels in order so the compiler can process adjacent colors
 * together. Keep this loop separate so the compiler sees the validated
 * non-overlapping buffers. The source alpha bit is ignored for backgrounds. */
static void __attribute__((noinline)) expand_background(const uint8_t *restrict source, uint32_t *restrict pixels)
{
#if defined(__BYTE_ORDER__) && __BYTE_ORDER__ == __ORDER_LITTLE_ENDIAN__
    /* ABGR words are R, G, B, A bytes in little-endian memory. */
    unsigned char *destination = (unsigned char *)pixels;
    for (size_t i = 0; i < T64V_ORIGINAL_MENU_PIXELS; i++) {
        unsigned high = source[2*i], low = source[2*i+1];
        unsigned red = high & 0xf8U;
        unsigned green = ((high << 5) | (low >> 3)) & 0xf8U;
        unsigned blue = (low << 2) & 0xf8U;
        destination[4*i] = (unsigned char)(red | (red >> 5));
        destination[4*i+1] = (unsigned char)(green | (green >> 5));
        destination[4*i+2] = (unsigned char)(blue | (blue >> 5));
        destination[4*i+3] = 255;
    }
#else
    for (size_t i = 0; i < T64V_ORIGINAL_MENU_PIXELS; i++, source += 2)
        pixels[i] = t64v_rdp_decode_rgba16_m750(source) | 0xff000000U;
#endif
}
/* Each bit in expanded RGB555 comes from one source bit. Expanding the
 * two bytes separately and ORing them is exact, including the split green field. */
int t64v_boot_background_table_m709(const T64VBootServiceM596 *s, uint32_t *scratch,
    size_t count, const T64VBackgroundColorsM709 *colors)
{
    const T64VBoardBuffer r[] = {{s,sizeof(*s)}, {scratch,T64V_ORIGINAL_MENU_PIXELS*4U},
                                 {colors,colors ? sizeof(*colors) : 0}};
    if(count<T64V_ORIGINAL_MENU_PIXELS||!t64v_board_buffers_disjoint(r,3))return -1;
    if(!s->display_guest)return 1;
    const uint8_t *src=t64v_boot_background_source_m724(s);
    if(!src)return -1;
    if (colors) {
        for (size_t i = 0; i < T64V_ORIGINAL_MENU_PIXELS; i++, src += 2)
            scratch[i] = colors->high[src[0]] | colors->low[src[1]];
    } else {
        expand_background(src, scratch);
    }
    return 0;
}
int t64v_boot_background_m604(const T64VBootServiceM596 *s,uint32_t *scratch,size_t count)
{
    return t64v_boot_background_table_m709(s,scratch,count,NULL);
}
#ifdef T64V_BACKDROP_REUSE_M905
static void count_m905(uint64_t *v){if(*v!=UINT64_MAX)++*v;}
int t64v_boot_background_cached_m905(const T64VBootServiceM596 *s,
    uint32_t *pixels,size_t count,T64VBackdropReuseM905 *cache)
{
    if(!cache)return t64v_boot_background_m604(s,pixels,count);
    const T64VBoardBuffer r[]={{s,sizeof(*s)},{pixels,76800U*4U},{cache,sizeof(*cache)}};
    if(count<76800||!t64v_board_buffers_disjoint(r,3))return -1;
    if(!s->display_guest)return 1;
    const uint8_t *src=t64v_boot_background_source_m724(s);
    if(!src)return -1;
    /* The live fade can replace scratch bytes on every frame. Do not
     * add a second full-image copy or comparison to those frames. */
    if(s->render.transition.gate.busy){
        expand_background(src,pixels);count_m905(&cache->bypasses);return 0;
    }
    if(cache->valid==1&&!memcmp(cache->source,src,sizeof cache->source)){
        memcpy(pixels,cache->pixels,sizeof cache->pixels);
        count_m905(&cache->hits);return 0;
    }
    expand_background(src,pixels);
    memcpy(cache->source,src,sizeof cache->source);
    memcpy(cache->pixels,pixels,sizeof cache->pixels);
    cache->valid=1;count_m905(&cache->misses);return 0;
}
#endif
int t64v_boot_menu_surface_m602(const T64VSessionMenuAssetsM566 *a,
    const T64VBootWorkerM580 *w,const T64VBootServiceM596 *s,
    uint32_t *scratch,uint32_t *pixels,size_t count)
{
    const size_t bytes=T64V_ORIGINAL_MENU_PIXELS*sizeof(*pixels);
    if(count<T64V_ORIGINAL_MENU_PIXELS)return -1;
    const T64VBoardBuffer r[]={{a,sizeof(*a)},{w,sizeof(*w)},{s,sizeof(*s)},
        {scratch,bytes},{pixels,bytes}};
    if(!t64v_board_buffers_disjoint(r,5)||!a->ready||!a->text.ready||!a->atlas.ready||!a->style.ready)return -1;
    if(t64v_read_be16(w->scene+20)!=4||!s->display_guest)return 1;
    int rc=t64v_boot_background_m604(s,scratch,T64V_ORIGINAL_MENU_PIXELS);
    if(!rc)rc=t64v_boot_menu_overlay_m629(a,w,scratch,count);
    if(rc)return rc;
    memcpy(pixels,scratch,bytes);return 0;
}
int t64v_boot_menu_overlay_m629(const T64VSessionMenuAssetsM566 *a,const T64VBootWorkerM580 *w,uint32_t *scratch,size_t count)
{
    const T64VBoardBuffer r[]={{a,sizeof(*a)},{w,sizeof(*w)},{scratch,76800U*4}};
    if(count<76800||!t64v_board_buffers_disjoint(r,3)||!a->ready||!a->text.ready||!a->atlas.ready||!a->style.ready||
       t64v_read_be16(w->scene+20)!=4)return -1;
    int p=t64v_read_be16(w->scene+40);
    if(p<0||p>3)return -1;
    T64VOriginalMenuColors colors;
    if(t64v_original_menu_colors(&a->style,(uint16_t)t64v_read_be16(w->scene+60),
        t64v_read_be16(w->scene+58),p,&colors))return -1;
    for(unsigned i=0;i<colors.count;i++){
        unsigned j=colors.first_label+i;
        if(j>=T64V_TEXT_PREVIEW_LABELS||!a->text.lengths[j]||
           a->text.lengths[j]>=T64V_TEXT_PREVIEW_LABEL_CAPACITY||
           a->text.labels[j][a->text.lengths[j]]!=0)return -1;
        const T64VOriginalMenuTextPlacement *place=&a->geometry.labels[j];
        if(t64v_alternate_text_dl_cpu_draw_blended_m566(a->text.labels[j],
            a->text.lengths[j]+1,a->text.selectors,sizeof(a->text.selectors),
            a->text.widths,sizeof(a->text.widths),a->atlas.rgba8888,sizeof(a->atlas.rgba8888),
            scratch,T64V_ORIGINAL_MENU_PIXELS,320,240,320,
            (uint32_t)(int32_t)place->center_x,(uint32_t)(int32_t)place->original_y,
            place->spacing,place->alignment,colors.rgba[i],NULL))return -1;
    }
    return 0;
}
