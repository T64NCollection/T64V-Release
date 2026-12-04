#include "t64v_setup_menu_m571.h"
#include "../../romloader/t64v_board_buffers_internal.h"
#include "../recovered/alternate_text_dl_cpu.h"
#include <string.h>
static const uint32_t tables[T64V_SETUP_LISTS_M571]={
    0x80046bf8U,0x80046c28U,0x80046c58U,0x80046c88U,0x80046cc8U,0x80046d08U,0x80046d98U,
    0x80047c78U,0x80046de8U,0x80046e08U,0x80046e38U,0x80046e68U};
static const unsigned counts[T64V_SETUP_LISTS_M571]={2,2,2,3,3,2,4,4,1,2,2,3};
#define BIAS 0x7ffff400U
static int load_label(T64VRom *rom,const uint8_t *p,T64VSetupLabelM571 *l,unsigned fixed,unsigned value_spacing)
{
    uint32_t addr=t64v_read_be32(p),flags=t64v_read_be32(p+8);
    if(addr<0x80000400U||addr>0x8004E3B0U-sizeof(l->text)||
       (flags&0x00fffffcU)!=(fixed<<16))return -1;
    if(t64v_rom_read(rom,addr-BIAS,l->text,sizeof(l->text)))return -1;
    while(l->length<sizeof(l->text)&&l->text[l->length]){
        uint8_t c=l->text[l->length++];
        if(c<32||c>126)return -1;
    }
    if(!l->length||l->length>=sizeof(l->text))return -1;
    l->x=t64v_read_be16(p+4);l->y=t64v_read_be16(p+6);
    l->flag12=t64v_read_be16(p+12);l->flag14=t64v_read_be16(p+14);
    l->spacing=flags>>24;l->alignment=flags&3U;l->fixed_width=(uint8_t)fixed;
    if(fixed&&(l->alignment!=1||l->spacing!=value_spacing))return -1;
    return 0;
}
int t64v_setup_label_load_m730(T64VRom *rom,const uint8_t record[16],
    T64VSetupLabelM571 *out,unsigned fixed)
{
    if(!rom||!rom->file||!rom->fully_verified||(fixed!=0&&fixed!=8))return -1;
    const T64VBoardBuffer r[]={{rom,sizeof(*rom)},{rom->cache,rom->cache_size},
        {record,16},{out,sizeof(*out)}};
    if(!t64v_board_buffers_disjoint(r,4)||(fixed&&record[8]>1))return -1;
    T64VSetupLabelM571 next={0};
    if(load_label(rom,record,&next,fixed,record[8]))return -1;
    *out=next;return 0;
}
static const uint32_t value_tables[]={0x80046ea8U,0x800470a8U,0x80047118U};
static const unsigned value_counts[]={31,6,7},value_offsets[]={0,31,37};
int t64v_setup_menu_assets_m571(T64VRom *rom,T64VSetupMenuAssetsM571 *out)
{
    if(!rom||!out||!rom->file||!rom->fully_verified)return -1;
    const T64VBoardBuffer r[]={{rom,sizeof(*rom)},{rom->cache,rom->cache_size},{out,sizeof(*out)}};
    if(!t64v_board_buffers_disjoint(r,3))return -1;
    T64VSetupMenuAssetsM571 a={0};
    for(unsigned i=0;i<T64V_SETUP_LISTS_M571;i++){
        T64VSetupLabelListM571 *list=&a.lists[i];
        uint8_t records[(T64V_SETUP_LABELS_M571+1)*16];
        list->table=tables[i];list->count=counts[i];
        if(t64v_rom_read(rom,list->table-BIAS,records,16U*(list->count+1))||
           t64v_read_be32(records+16U*list->count))return -1;
        for(unsigned j=0;j<list->count;j++)
            if(load_label(rom,records+16U*j,&list->labels[j],0,1))return -1;
    }
    for(unsigned i=0;i<3;i++){
        uint8_t rec[16];
        for(unsigned j=0;j<value_counts[i];j++){
            if(t64v_rom_read(rom,value_tables[i]-BIAS+16U*j,rec,16)||
               load_label(rom,rec,&a.values[value_offsets[i]+j],8,1))return -1;
        }
        if(t64v_rom_read(rom,value_tables[i]-BIAS+16U*value_counts[i],rec,16)||t64v_read_be32(rec))return -1;
    }
    a.ready=1;*out=a;return 0;
}
static int draw_list_labels(const T64VSetupLabelListM571 *list,const T64VSessionMenuAssetsM566 *font,
    const T64VSetupRenderListM570 *v,uint32_t *scratch)
{
    for(unsigned k=0;k<list->count;k++){
        const T64VSetupLabelM571 *l=&list->labels[k];
        if(!l->length||l->length>=sizeof(l->text)||l->text[l->length]||
           l->alignment>3)return -1;
        uint32_t rgba=t64v_original_render_record_color(l->flag12,l->flag14,k,v->index,
            (uint8_t)v->alpha,(uint32_t)v->mask,&font->style.palette);
        if(t64v_alternate_text_dl_cpu_draw_blended_m566(l->text,l->length+1,
            font->text.selectors,sizeof(font->text.selectors),font->text.widths,sizeof(font->text.widths),
            font->atlas.rgba8888,sizeof(font->atlas.rgba8888),scratch,T64V_ORIGINAL_MENU_PIXELS,
            320,240,320,(uint32_t)(int32_t)l->x,(uint32_t)(int32_t)l->y,l->spacing,l->alignment,rgba,NULL))
            return -1;
    }
    return 0;
}
static int draw_lists(const T64VSetupMenuAssetsM571 *a,const T64VSessionMenuAssetsM566 *font,
    const T64VSetupRenderListM570 *lists,unsigned count,uint32_t *scratch)
{
    for(unsigned i=0;i<count;i++){
        const T64VSetupRenderListM570 *v=&lists[i];unsigned j=0;
        while(j<T64V_SETUP_LISTS_M571&&a->lists[j].table!=v->table)j++;
        if(j>=T64V_SETUP_LISTS_M571||v->alpha>255)return -1;
        const T64VSetupLabelListM571 *list=&a->lists[j];
        if(list->count!=counts[j]||v->index<0||v->index>=(int32_t)list->count)return -1;
        if(draw_list_labels(list,font,v,scratch))return -1;
    }
    return 0;
}
int t64v_setup_list_draw_m730(const T64VSetupLabelListM571 *list,
    const T64VSessionMenuAssetsM566 *font,const T64VSetupRenderListM570 *q,
    uint32_t *scratch,size_t count)
{
    const T64VBoardBuffer r[]={{list,sizeof(*list)},{font,sizeof(*font)},
        {q,sizeof(*q)},{scratch,T64V_ORIGINAL_MENU_PIXELS*4U}};
    if(count<T64V_ORIGINAL_MENU_PIXELS||!t64v_board_buffers_disjoint(r,4)||
       !font->ready||!font->text.ready||!font->atlas.ready||!font->style.ready||
       !list->count||list->count>T64V_SETUP_LABELS_M571||list->table!=q->table||
       q->alpha>255||q->index<0||q->index>=(int32_t)list->count)return -1;
    for(unsigned i=0;i<list->count;i++){
        const T64VSetupLabelM571 *l=&list->labels[i];
        if(l->fixed_width||!l->length||l->length>=sizeof(l->text)||l->text[l->length])return -1;
        for(size_t j=0;j<l->length;j++)if(l->text[j]<32||l->text[j]>126)return -1;
    }
    return draw_list_labels(list,font,q,scratch);
}
int t64v_setup_menu_surface_m571(const T64VSetupMenuAssetsM571 *a,
    const T64VSessionMenuAssetsM566 *font,const T64VSetupRenderRequestM570 *q,
    uint32_t bg,uint32_t *scratch,uint32_t *pixels,size_t count,T64VSetupMenuCacheM571 *cache)
{
    size_t bytes=T64V_ORIGINAL_MENU_PIXELS*sizeof(*pixels);
    if(count<T64V_ORIGINAL_MENU_PIXELS)return -1;
    const T64VBoardBuffer r[]={{a,sizeof(*a)},{font,sizeof(*font)},{q,sizeof(*q)},
        {scratch,bytes},{pixels,bytes},{cache,sizeof(*cache)}};
    if(!t64v_board_buffers_disjoint(r,6)||!a->ready||!font->ready||!font->text.ready||
       !font->atlas.ready||!font->style.ready||q->count<2||q->count>3||
       (bg>>24)!=255U||cache->ready>1)return -1;
    if(cache->ready&&cache->background==bg&&cache->request.count==q->count&&
       !memcmp(cache->request.lists,q->lists,q->count*sizeof(q->lists[0])))return 1;
    for(size_t i=0;i<T64V_ORIGINAL_MENU_PIXELS;i++)scratch[i]=bg;
    if(t64v_setup_overlay_m604(a,font,q,scratch,count))return -1;
    memcpy(pixels,scratch,bytes);
    *cache=(T64VSetupMenuCacheM571){.request=*q,.background=bg,.ready=1};
    return 0;
}

/* Source 1C380 fixed-width branch: center actual ink in the fixed 8px
 * cell and use source row3..15. Existing settings use spacing1; join uses0.
 * Opaque developer compositing of selected white or unselected 127 gray. */
static int draw_value(const T64VSetupLabelM571 *l,const T64VSessionMenuAssetsM566 *f,
    unsigned selected,uint32_t *dst,unsigned spacing)
{
    if(spacing>1||l->fixed_width!=8||l->spacing!=spacing||l->alignment!=1||!l->length||
       l->length>=sizeof(l->text)||l->text[l->length]||selected>1)return -1;
    for(size_t i=0;i<l->length;i++){
        unsigned c=l->text[i];
        if(c>=128)return -1;
        unsigned g=f->text.selectors[c];
        if(g>=40||f->text.widths[g]>16)return -1;
        unsigned w=f->text.widths[g];
        /* Arithmetic shift in source rounds negative odd differences down. */
        int diff=8-(int)w,center=diff>=0?diff/2:-((-diff+1)/2);
        if(!g)continue;
        for(unsigned y=0;y<13;y++)for(unsigned x=0;x<w;x++){
            int px=l->x+(int)(8U+spacing)*(int)i+center+(int)x,py=l->y+3+(int)y;
            if(px<0||px>=320||py<0||py>=240)continue;
            const uint8_t *p=f->atlas.rgba8888+(g-1)*1024+((y+3)*16+x)*4;
            if(!p[3])continue;
            unsigned tint=selected?255:127;
            dst[py*320+px]=0xff000000U|((p[2]*tint/255U)<<16)|
                ((p[1]*tint/255U)<<8)|(p[0]*tint/255U);
        }
    }
    return 0;
}
int t64v_setup_value_draw_m730(const T64VSetupLabelM571 *label,
    const T64VSessionMenuAssetsM566 *font,unsigned selected,uint32_t *scratch,size_t count)
{
    const T64VBoardBuffer r[]={{label,sizeof(*label)},{font,sizeof(*font)},
        {scratch,T64V_ORIGINAL_MENU_PIXELS*4U}};
    if(count<T64V_ORIGINAL_MENU_PIXELS||!t64v_board_buffers_disjoint(r,3)||
       !font->ready||!font->text.ready||!font->atlas.ready||
       !label->length||label->length>=sizeof(label->text)||label->text[label->length])return -1;
    for(size_t j=0;j<label->length;j++)if(label->text[j]<32||label->text[j]>126)return -1;
    return draw_value(label,font,selected,scratch,label->spacing);
}
int t64v_setup_overlay_m604(const T64VSetupMenuAssetsM571 *a,
    const T64VSessionMenuAssetsM566 *f,const T64VSetupRenderRequestM570 *q,
    uint32_t *scratch,size_t count)
{
    const T64VBoardBuffer r[]={{a,sizeof(*a)},{f,sizeof(*f)},{q,sizeof(*q)},
        {scratch,T64V_ORIGINAL_MENU_PIXELS*4U}};
    if(count<T64V_ORIGINAL_MENU_PIXELS||!t64v_board_buffers_disjoint(r,4)||
       !a->ready||!f->ready||!f->text.ready||!f->atlas.ready||!f->style.ready||
       q->count<2||q->count>3)return -1;
    return draw_lists(a,f,q->lists,q->count,scratch);
}
int t64v_settings_overlay_m604(const T64VSetupMenuAssetsM571 *a,
    const T64VSessionMenuAssetsM566 *f,const T64VSettingsRenderM574 *q,
    uint32_t *scratch,size_t count)
{
    const T64VBoardBuffer r[]={{a,sizeof(*a)},{f,sizeof(*f)},{q,sizeof(*q)},
        {scratch,T64V_ORIGINAL_MENU_PIXELS*4U}};
    if(count<T64V_ORIGINAL_MENU_PIXELS||!t64v_board_buffers_disjoint(r,4)||
       !a->ready||!f->ready||!f->text.ready||!f->atlas.ready||!f->style.ready||
       q->label_count!=4||!q->count||q->count>3)return -1;
    if(draw_lists(a,f,q->labels,q->label_count,scratch))return -1;
    for(unsigned i=0;i<q->count;i++){
        const T64VSettingsValueM574 *v=&q->values[i];unsigned j=0;
        while(j<3&&value_tables[j]!=v->table)j++;
        if(j>=3||v->value>=value_counts[j]||
           draw_value(&a->values[value_offsets[j]+v->value],f,v->selected,scratch,1))return -1;
    }
    return 0;
}
int t64v_settings_menu_surface_m575(const T64VSetupMenuAssetsM571 *a,
    const T64VSessionMenuAssetsM566 *f,const T64VSettingsRenderM574 *q,
    uint32_t bg,uint32_t *scratch,uint32_t *pixels,size_t count,T64VSettingsMenuCacheM575 *cache)
{
    size_t bytes=T64V_ORIGINAL_MENU_PIXELS*sizeof(*pixels);
    if(count<T64V_ORIGINAL_MENU_PIXELS)return -1;
    const T64VBoardBuffer r[]={{a,sizeof(*a)},{f,sizeof(*f)},{q,sizeof(*q)},
        {scratch,bytes},{pixels,bytes},{cache,sizeof(*cache)}};
    if(!t64v_board_buffers_disjoint(r,6)||!a->ready||!f->ready||!f->text.ready||
       !f->atlas.ready||!f->style.ready||q->label_count!=4||!q->count||q->count>3||
       bg>>24!=255U||cache->ready>1)return -1;
    if(cache->ready&&cache->background==bg&&!memcmp(&cache->request,q,sizeof(*q)))return 1;
    for(size_t i=0;i<T64V_ORIGINAL_MENU_PIXELS;i++)scratch[i]=bg;
    if(t64v_settings_overlay_m604(a,f,q,scratch,count))return -1;
    memcpy(pixels,scratch,bytes);
    *cache=(T64VSettingsMenuCacheM575){.request=*q,.background=bg,.ready=1};return 0;
}
