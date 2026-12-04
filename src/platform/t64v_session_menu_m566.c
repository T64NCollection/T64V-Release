#include "t64v_session_menu_m566.h"
#include "../../romloader/t64v_board_buffers_internal.h"
#include "../recovered/alternate_text_dl_cpu.h"
#include "../recovered/alternate_glyph_rgba8888_batch.h"
#include <stdlib.h>
#include <string.h>
static int menu_assets(T64VRom *rom,const uint8_t *tiles,T64VSessionMenuAssetsM566 *out)
{
    if(!rom||!out||!rom->file||!rom->fully_verified)return -1;
    const T64VBoardBuffer r[]={{rom,sizeof(*rom)},{rom->cache,rom->cache_size},{out,sizeof(*out)},{tiles,tiles?20480:0}};
    if(!t64v_board_buffers_disjoint(r,4))return -1;
    T64VSessionMenuAssetsM566 *a=calloc(1,sizeof(*a));if(!a)return -1;
    int rc=t64v_text_preview_load(rom,&a->text);
    if(!rc){
        if(tiles){
            rc=t64v_alternate_glyph_rgba8888_batch(tiles,20480,a->atlas.rgba8888,sizeof(a->atlas.rgba8888));
            if(!rc)a->atlas.ready=1;
        }else rc=t64v_atlas_preview_load(rom,&a->atlas);
    }
    if(!rc)rc=t64v_original_menu_geometry_load(rom,&a->text,&a->geometry);
    if(!rc)rc=t64v_original_menu_style_load(rom,&a->style);
    if(!rc){a->ready=1;*out=*a;}
    free(a);return rc;
}
int t64v_session_menu_assets_m566(T64VRom *rom,T64VSessionMenuAssetsM566 *out)
{
    return menu_assets(rom,NULL,out);
}
int t64v_session_menu_assets_tiles_m624(T64VRom *rom,const uint8_t tiles[20480],T64VSessionMenuAssetsM566 *out)
{
    if(!tiles)return -1;
    return menu_assets(rom,tiles,out);
}
int t64v_session_menu_key_m566(const T64VMultiFrameM505 *f,T64VSessionMenuKeyM566 *out)
{
    const T64VBoardBuffer r[]={{f,sizeof(*f)},{out,sizeof(*out)}};
    if(!t64v_board_buffers_disjoint(r,2))return -1;
    const uint8_t *s=f->setup.scene;
    int p=t64v_read_be16(s+40);
    if(t64v_read_be16(s+20)!=4||f->worker.stop_pc!=0x8001FA70U||
       p<0||p>3)return -1;
    *out=(T64VSessionMenuKeyM566){(uint16_t)t64v_read_be16(s+60),
        t64v_read_be16(s+58),(int16_t)p};
    return 0;
}
int t64v_session_menu_surface_m566(const T64VSessionMenuAssetsM566 *a,
    const T64VSessionMenuKeyM566 *k,uint32_t background,uint32_t *scratch,
    uint32_t *pixels,size_t count,T64VSessionMenuSurfaceM566 *cache)
{
    const size_t bytes=T64V_ORIGINAL_MENU_PIXELS*sizeof(*pixels);
    if(count<T64V_ORIGINAL_MENU_PIXELS)return -1;
    const T64VBoardBuffer r[]={{a,sizeof(*a)},{k,sizeof(*k)},{scratch,bytes},
        {pixels,bytes},{cache,sizeof(*cache)}};
    if(!t64v_board_buffers_disjoint(r,5)||!a->ready||!a->text.ready||
       !a->atlas.ready||!a->style.ready||k->parameter<0||k->parameter>3||
       (background>>24)!=255U||cache->ready>1)return -1;
    if(cache->ready&&cache->background==background&&cache->key.halfword==k->halfword&&
       cache->key.initializer==k->initializer&&cache->key.parameter==k->parameter)return 1;
    T64VSessionMenuSurfaceM566 result={.key=*k,.background=background,.ready=1};
    if(t64v_original_menu_colors(&a->style,k->halfword,k->initializer,k->parameter,&result.colors))
        return -1;
    for(size_t i=0;i<T64V_ORIGINAL_MENU_PIXELS;i++)scratch[i]=background;
    for(unsigned i=0;i<result.colors.count;i++){
        unsigned j=result.colors.first_label+i;
        if(j>=T64V_TEXT_PREVIEW_LABELS||!a->text.lengths[j]||
           a->text.lengths[j]>=T64V_TEXT_PREVIEW_LABEL_CAPACITY||
           a->text.labels[j][a->text.lengths[j]]!=0)return -1;
        const T64VOriginalMenuTextPlacement *g=&a->geometry.labels[j];
        if(t64v_alternate_text_dl_cpu_draw_blended_m566(a->text.labels[j],
            a->text.lengths[j]+1,a->text.selectors,sizeof(a->text.selectors),
            a->text.widths,sizeof(a->text.widths),a->atlas.rgba8888,sizeof(a->atlas.rgba8888),
            scratch,T64V_ORIGINAL_MENU_PIXELS,T64V_ORIGINAL_MENU_W,T64V_ORIGINAL_MENU_H,
            T64V_ORIGINAL_MENU_W,(uint32_t)(int32_t)g->center_x,(uint32_t)(int32_t)g->original_y,
            g->spacing,g->alignment,result.colors.rgba[i],NULL))return -1;
    }
    memcpy(pixels,scratch,bytes);*cache=result;return 0;
}
