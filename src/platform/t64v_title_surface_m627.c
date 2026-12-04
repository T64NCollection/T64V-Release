#include "t64v_title_surface_m627.h"
#include "../recovered/scene_title_request_m626.h"
#include "../recovered/alternate_text_dl_cpu.h"
#include "../recovered/marked_rows.h"
#include "../../romloader/t64v_board_buffers_internal.h"
#include <string.h>
int t64v_title_assets_m627(T64VRom *rom,const T64VSessionMenuAssetsM566 *a,T64VTitleAssetsM627 *out)
{
    if(!rom||!rom->fully_verified)return -1;
    const T64VBoardBuffer r[]={{rom,sizeof(*rom)},{rom->cache,rom->cache_size},{a,sizeof(*a)},{out,sizeof(*out)}};
    if(!t64v_board_buffers_disjoint(r,4)||!a->ready||!a->style.ready)return -1;
    uint8_t rec[20];T64VTitleAssetsM627 n={0};
    if(t64v_rom_read(rom,0x80046b58U-0x7ffff400U,rec,sizeof(rec))||t64v_read_be32(rec+16))return -1;
    uint32_t pc=t64v_read_be32(rec);
    if(pc!=0x8004b1e0U||t64v_rom_read(rom,pc-0x7ffff400U,n.text,sizeof(n.text)))return -1;
    while(n.length<sizeof(n.text)&&n.text[n.length]){
        unsigned c=n.text[n.length];if(c>=128||a->text.selectors[c]>=40)return -1;
        n.length++;
    }
    n.flags=t64v_read_be32(rec+8);
    if(!n.length||n.length==sizeof(n.text)||(n.flags&0x00fffffcU))return -1;
    n.x=t64v_read_be16(rec+4);n.y=t64v_read_be16(rec+6);
    n.rgba=t64v_original_render_record_color(t64v_read_be16(rec+12),t64v_read_be16(rec+14),0,0,255,1,&a->style.palette);
    n.ready=1;*out=n;return 0;
}
int t64v_title_surface_m627(const T64VTitleAssetsM627 *t,const T64VSessionMenuAssetsM566 *a,const T64VBootWorkerM580 *w,const T64VBootServiceM596 *s,uint32_t *scratch,uint32_t *pixels,size_t count)
{
    size_t bytes=76800U*4;
    const T64VBoardBuffer r[]={{t,sizeof(*t)},{a,sizeof(*a)},{w,sizeof(*w)},{s,sizeof(*s)},{scratch,bytes},{pixels,bytes}};
    if(count<76800||!t64v_board_buffers_disjoint(r,6)||!t->ready||!a->ready||!a->atlas.ready||
       !t->length||t->length>=sizeof(t->text)||t->text[t->length]||(t->flags&0x00fffffcU))return -1;
    T64VTitleRequestM626 q;
    if(t64v_title_request_m626(w->scene,sizeof(w->scene),&q))return -1;
    int rc=t64v_boot_background_m604(s,scratch,count);if(rc)return rc;
    if(q.visible&&t64v_alternate_text_dl_cpu_draw_blended_m566(t->text,t->length+1,a->text.selectors,sizeof(a->text.selectors),a->text.widths,sizeof(a->text.widths),a->atlas.rgba8888,sizeof(a->atlas.rgba8888),scratch,76800,320,240,320,(uint32_t)(int32_t)t->x,(uint32_t)(int32_t)t->y,t->flags>>24,t->flags&3,t->rgba,NULL))return -1;
    memcpy(pixels,scratch,bytes);return 0;
}
