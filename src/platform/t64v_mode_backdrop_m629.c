#include "t64v_mode_backdrop_m629.h"
#include "../recovered/scene_mode_backdrop_m628.h"
#include "../recovered/marked_rows.h"
#include "../../romloader/t64v_board_buffers_internal.h"
#include <stdlib.h>
#include <string.h>
static unsigned expand(unsigned v){return (v<<3)|(v>>2);}
static uint32_t color(unsigned v)
{
    return (expand(v>>11))|(expand((v>>6)&31U)<<8)|(expand((v>>1)&31U)<<16)|0xff000000U;
}
int t64v_mode_backdrop_assets_m629(T64VRom *rom,const T64VColdGraphicsM623 *g,T64VModeBackdropM629 *out)
{
    if(!rom||!rom->fully_verified)return -1;
    const T64VBoardBuffer r[]={{rom,sizeof(*rom)},{rom->cache,rom->cache_size},{g,sizeof(*g)},{out,sizeof(*out)}};
    if(!t64v_board_buffers_disjoint(r,4)||g->hook_mask!=15U)return -1;
    uint8_t static_dl[88],texel[2],scene[360]={0};scene[21]=4;
    T64VModeBackdropM628 cmd;
    if(t64v_mode_backdrop_m628(scene,sizeof(scene),0x80270800U,g->b_data.table[0],&cmd)||
       g->b_data.table[0]!=g->b.command_guest||t64v_read_be32(g->b_data.commands+44)!=g->b.source_guest[0]+76800U||
       t64v_rom_read(rom,cmd.words[1]-0x7ffff400U,static_dl,sizeof(static_dl))||
       t64v_read_be32(static_dl)!=0x06000000U||t64v_read_be32(static_dl+8)!=0xfa000000U||
       t64v_read_be32(static_dl+24)!=0xfd100000U||t64v_read_be32(static_dl+80)!=0xb8000000U)return -1;
    uint32_t source=t64v_read_be32(static_dl+28),prim=t64v_read_be32(static_dl+12);
    if(source!=0x80046a30U||t64v_rom_read(rom,source-0x7ffff400U,texel,sizeof(texel)))return -1;
    unsigned c=(uint16_t)t64v_read_be16(texel);
    if(!(c&1U))return -1;
    T64VModeBackdropM629 *n=calloc(1,sizeof(*n));if(!n)return T64V_ROM_ERR_MEMORY;
    n->rectangle_rgba=(expand(c>>11)*(prim>>24)/255U)<<24|
        (expand((c>>6)&31U)*((prim>>16)&255U)/255U)<<16|
        (expand((c>>1)&31U)*((prim>>8)&255U)/255U)<<8|(prim&255U);
    n->x0=(uint16_t)(((cmd.words[3]>>12)&0xfffU)/4);n->y0=(uint16_t)((cmd.words[3]&0xfffU)/4);
    n->x1=(uint16_t)(((cmd.words[2]>>12)&0xfffU)/4);n->y1=(uint16_t)((cmd.words[2]&0xfffU)/4);
    memcpy(n->indexed,g->b_data.source[0],sizeof(n->indexed));n->ready=1;
    *out=*n;free(n);return 0;
}
int t64v_mode_backdrop_overlay_m629(const T64VModeBackdropM629 *a,uint32_t *pixels,size_t count)
{
    const T64VBoardBuffer r[]={{a,sizeof(*a)},{pixels,76800U*4}};
    if(count<76800||!t64v_board_buffers_disjoint(r,2)||a->ready!=1||
       a->x0>=a->x1||a->y0>=a->y1||a->x1>320||a->y1>240)return -1;
    unsigned alpha=a->rectangle_rgba&255U;
    for(unsigned y=a->y0;y<a->y1;y++)for(unsigned x=a->x0;x<a->x1;x++){
        uint32_t v=pixels[y*320+x],out=0xff000000U;
        for(unsigned c=0;c<3;c++){
            unsigned shift=c*8,fg=(a->rectangle_rgba>>(24-shift))&255U,bg=(v>>shift)&255U;
            out|=((fg*alpha+bg*(255-alpha)+127)/255)<<shift;
        }
        pixels[y*320+x]=out;
    }
    for(unsigned i=0;i<76800;i++){
        unsigned v=(uint16_t)t64v_read_be16(a->indexed+76800U+2*a->indexed[i]);
        if(v&1U)pixels[i]=color(v);
    }
    return 0;
}
int t64v_mode_surface_m629(const T64VModeBackdropM629 *bg,const T64VSessionMenuAssetsM566 *a,const T64VBootWorkerM580 *w,const T64VBootServiceM596 *s,uint32_t *scratch,uint32_t *pixels,size_t count)
{
    size_t bytes=76800U*4;
    const T64VBoardBuffer r[]={{bg,sizeof(*bg)},{a,sizeof(*a)},{w,sizeof(*w)},{s,sizeof(*s)},{scratch,bytes},{pixels,bytes}};
    if(count<76800||!t64v_board_buffers_disjoint(r,6))return -1;
    if(t64v_read_be16(w->scene+20)!=4)return 1;
    int rc=t64v_boot_background_m604(s,scratch,count);if(rc)return rc;
    rc=t64v_mode_backdrop_overlay_m629(bg,scratch,count);if(rc)return rc;
    rc=t64v_boot_menu_overlay_m629(a,w,scratch,count);if(rc)return rc;
    memcpy(pixels,scratch,bytes);return 0;
}
