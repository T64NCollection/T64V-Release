#include "t64v_join_menu_m730.h"
#include "../../romloader/t64v_board_buffers_internal.h"
#include "../../romloader/t64v_join_setup_internal.h"
#include "../recovered/alternate_text_dl_cpu.h"
#include "../recovered/marked_rows.h"
#include <stdlib.h>
#include <string.h>
#define BIAS 0x7ffff400U
static const uint32_t strings[T64V_JOIN_STRINGS_M730]={
    0x8004b84cU,0x8004b854U,0x8004b85cU,0x8004b864U,
    0x8004b86cU,0x8004b870U,0x8004b878U,0x8004b87cU
};
static int read_at(T64VRom *rom,uint32_t address,void *out,size_t bytes)
{
    if(address<0x80000400U||address>0x8004e3b0U||
       bytes>0x8004e3b0U-address)return -1;
    return t64v_rom_read(rom,address-BIAS,out,bytes);
}
static int load_list(T64VRom *rom,uint32_t address,T64VSetupLabelListM571 *out)
{
    uint8_t records[48];
    if((address&7U)||read_at(rom,address,records,sizeof records)||t64v_read_be32(records+32))return -1;
    out->table=address;out->count=2;
    for(unsigned i=0;i<2;i++)
        if(t64v_setup_label_load_m730(rom,records+16*i,&out->labels[i],0))return -1;
    return 0;
}
static int load_values(T64VRom *rom,uint32_t address,T64VSetupLabelM571 *out,unsigned count)
{
    uint8_t record[16];
    if((address&7U)||address<0x80000400U||count>31U||
       address>0x8004e3b0U-16U*(count+1U))return -1;
    for(unsigned i=0;i<count;i++)
        if(read_at(rom,address+16*i,record,sizeof record)||
           t64v_setup_label_load_m730(rom,record,&out[i],8)||out[i].spacing!=0)return -1;
    return read_at(rom,address+16*count,record,sizeof record)||t64v_read_be32(record)?-1:0;
}
int t64v_join_menu_assets_m730(T64VRom *rom,T64VJoinMenuAssetsM730 *out)
{
    if(!rom||!rom->file||!rom->fully_verified)return -1;
    const T64VBoardBuffer r[]={{rom,sizeof(*rom)},{rom->cache,rom->cache_size},{out,sizeof(*out)}};
    if(!t64v_board_buffers_disjoint(r,3))return -1;
    T64VJoinMenuAssetsM730 *next=calloc(1,sizeof(*next));
    if(!next)return T64V_ROM_ERR_MEMORY;
    int rc=-1;uint8_t label_ptrs[16],value_ptrs[16];
    if(load_list(rom,0x80046d38U,&next->lists[0])||
       load_list(rom,0x80046d68U,&next->lists[5])||
       read_at(rom,0x80047268U,label_ptrs,sizeof label_ptrs)||
       read_at(rom,0x80047c68U,value_ptrs,sizeof value_ptrs))goto done;
    for(unsigned i=0;i<4;i++){
        uint32_t label=t64v_read_be32(label_ptrs+4*i),values=t64v_read_be32(value_ptrs+4*i);
        uint8_t tables[12];
        if(load_list(rom,label,&next->lists[i+1])||(values&3U)||
           read_at(rom,values,tables,sizeof tables)||t64v_read_be32(tables+8))goto done;
        T64VJoinValuesM730 *v=&next->values[i];
        v->table[0]=t64v_read_be32(tables);v->table[1]=t64v_read_be32(tables+4);
        if(v->table[0]==v->table[1]||
           load_values(rom,v->table[0],v->levels,T64V_JOIN_LEVELS_M730)||
           load_values(rom,v->table[1],v->heights,T64V_JOIN_HEIGHTS_M730))goto done;
    }
    for(unsigned i=0;i<T64V_JOIN_STRINGS_M730;i++){
        T64VJoinStringM730 *s=&next->strings[i];s->address=strings[i];
        if(read_at(rom,s->address,s->text,sizeof s->text))goto done;
        while(s->length<sizeof s->text&&s->text[s->length]){
            unsigned c=s->text[s->length++];
            if(c<32||c>126)goto done;
        }
        if(!s->length||s->length>=sizeof s->text)goto done;
    }
    next->ready=1;*out=*next;rc=0;
done:
    free(next);return rc;
}
static int draw_list(const T64VSetupMenuAssetsM571 *setup,const T64VSessionMenuAssetsM566 *font,
    const T64VJoinMenuAssetsM730 *join,const uint32_t a[5],uint32_t *scratch,size_t count)
{
    if(a[1]!=255||a[2]!=UINT32_MAX||a[3]>1||a[4])return -1;
    const T64VSetupLabelListM571 *list=NULL;
    if(a[0]==0x80046bf8U||a[0]==0x80046c28U||a[0]==0x80046c58U){
        unsigned header=(a[0]-0x80046bf8U)/48U;
        if(setup->lists[header].table!=a[0]||a[3]!=1)return -1;
        list=&setup->lists[header];
    }else{
        for(unsigned i=0;i<sizeof join->lists/sizeof join->lists[0];i++)if(join->lists[i].table==a[0]){
            if((i==0||i==5)&&a[3]!=1)return -1;
            list=&join->lists[i];break;
        }
    }
    if(!list||list->count!=2)return -1;
    T64VSetupRenderListM570 q={a[0],a[1],-1,(int32_t)a[3]};
    return t64v_setup_list_draw_m730(list,font,&q,scratch,count);
}
static int draw_value(const T64VSessionMenuAssetsM566 *font,const T64VJoinMenuAssetsM730 *join,
    const uint32_t a[5],uint32_t *scratch,size_t count)
{
    if(a[1]>1||a[3]||a[4])return -1;
    for(unsigned i=0;i<4;i++)for(unsigned row=0;row<2;row++)if(join->values[i].table[row]==a[0]){
        if(a[2]>=(row?T64V_JOIN_HEIGHTS_M730:T64V_JOIN_LEVELS_M730))return -1;
        const T64VSetupLabelM571 *label=row?&join->values[i].heights[a[2]]:&join->values[i].levels[a[2]];
        return t64v_setup_value_draw_m730(label,font,a[1],scratch,count);
    }
    return -1;
}
static int draw_text(const T64VSessionMenuAssetsM566 *font,const T64VJoinMenuAssetsM730 *join,
    const uint32_t a[5],uint32_t *scratch)
{
    static const uint32_t ys[8]={128,137,154,128,145,162,137,154};
    static const uint32_t colors[8]={0x7f7f7fffU,0x9fff9fffU,0x9fff9fffU,
        0xff9f9fffU,0xff9f9fffU,0xff9f9fffU,0x7f7f7f7fU,0x7f7f7f7fU};
    unsigned i=0;while(i<T64V_JOIN_STRINGS_M730&&strings[i]!=a[0])i++;
    if(i==T64V_JOIN_STRINGS_M730||a[1]<63||a[1]>258||(a[1]-63)%65||
       a[2]!=ys[i]||a[3]!=2||a[4]!=colors[i])return -1;
    const T64VJoinStringM730 *s=&join->strings[i];
    if(s->address!=a[0]||!s->length||s->length>=sizeof s->text||s->text[s->length])return -1;
    for(size_t j=0;j<s->length;j++)if(s->text[j]<32||s->text[j]>126)return -1;
    return t64v_alternate_text_dl_cpu_draw_blended_m566(s->text,s->length+1,
        font->text.selectors,sizeof font->text.selectors,font->text.widths,sizeof font->text.widths,
        font->atlas.rgba8888,sizeof font->atlas.rgba8888,scratch,T64V_ORIGINAL_MENU_PIXELS,
        320,240,320,a[1],a[2],0,2,a[4],NULL);
}
int t64v_join_overlay_m730(const T64VSetupMenuAssetsM571 *setup,
    const T64VSessionMenuAssetsM566 *font,const T64VJoinMenuAssetsM730 *join,
    const T64VJoinRenderRequestM729 *q,uint32_t *scratch,size_t count)
{
    const T64VBoardBuffer r[]={{setup,sizeof(*setup)},{font,sizeof(*font)},{join,sizeof(*join)},
        {q,sizeof(*q)},{scratch,T64V_ORIGINAL_MENU_PIXELS*4U}};
    if(count<T64V_ORIGINAL_MENU_PIXELS||!t64v_board_buffers_disjoint(r,5)||
       !setup->ready||!font->ready||!font->text.ready||!font->atlas.ready||!font->style.ready||
       join->ready!=1||!q->count||q->count>T64V_JOIN_RENDER_MAX_M729)return -1;
    for(unsigned i=0;i<q->count;i++){
        const T64VJoinRenderCommandM729 *v=&q->commands[i];const uint32_t *a=v->args;
        int rc;
        if(v->kind==T64V_JOIN_RENDER_LIST_M729)rc=draw_list(setup,font,join,a,scratch,count);
        else if(v->kind==T64V_JOIN_RENDER_VALUE_M729)rc=draw_value(font,join,a,scratch,count);
        else if(v->kind==T64V_JOIN_RENDER_TEXT_M729)rc=draw_text(font,join,a,scratch);
        else if(v->kind==T64V_JOIN_RENDER_SETUP_DL_M729){
            /* GBI state only: CPU draws carry their explicit font/color. */
            rc=a[0]!=0x06000000U||a[1]!=0x80045aa0U||a[2]||a[3]||a[4]?-1:0;
        }else return -1;
        if(rc)return rc;
    }
    return 0;
}
int t64v_boot_join_surface_m730(const T64VSessionMenuAssetsM566 *font,
    const T64VSetupMenuAssetsM571 *setup,const T64VJoinMenuAssetsM730 *join,
    const T64VBootWorkerM580 *worker,const T64VBootServiceM596 *service,
    uint32_t *scratch,uint32_t *pixels,size_t count)
{
    const size_t bytes=T64V_ORIGINAL_MENU_PIXELS*4U;
    const T64VBoardBuffer r[]={{font,sizeof(*font)},{setup,sizeof(*setup)},{join,sizeof(*join)},
        {worker,sizeof(*worker)},{service,sizeof(*service)},{scratch,bytes},{pixels,bytes}};
    if(count<T64V_ORIGINAL_MENU_PIXELS||!t64v_board_buffers_disjoint(r,7))return -1;
    if(!t64v_join_setup_selected(worker->scene)||t64v_read_be16(worker->scene+42)!=1)return 1;
    T64VJoinRenderRequestM729 q;
    int rc=t64v_original_join_render_m729(worker->scene,sizeof worker->scene,&q);
    if(!rc)rc=t64v_boot_background_m604(service,scratch,count);
    if(!rc)rc=t64v_join_overlay_m730(setup,font,join,&q,scratch,count);
    if(rc)return rc;
    memcpy(pixels,scratch,bytes);return 0;
}
