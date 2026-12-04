#include "t64v_vita_boot_image_m597.h"
#include "../../romloader/t64v_board_buffers_internal.h"
#include <string.h>
static int valid(const vita2d_texture *t)
{
    return t&&vita2d_texture_get_width(t)==320&&vita2d_texture_get_height(t)==240&&
        vita2d_texture_get_format(t)==SCE_GXM_TEXTURE_FORMAT_A8B8G8R8&&
        vita2d_texture_get_stride(t)>=1280U&&vita2d_texture_get_stride(t)<=UINT32_MAX/240U&&
        vita2d_texture_get_datap(t);
}
int t64v_vita_boot_image_init_m597(T64VVitaBootImageM597 *m)
{
    if(!m||m->texture)return -1;
    vita2d_texture *t=vita2d_create_empty_texture(320,240);
    if(!valid(t)){if(t)vita2d_free_texture(t);return -1;}
    vita2d_texture_set_filters(t,SCE_GXM_TEXTURE_FILTER_POINT,SCE_GXM_TEXTURE_FILTER_POINT);
    *m=(T64VVitaBootImageM597){t,0};return 0;
}
static uint8_t expand(unsigned n){return (uint8_t)((n<<3)|(n>>2));}
int t64v_vita_boot_image_prepare_m597(T64VVitaBootImageM597 *m,const T64VBootServiceM596 *s)
{
    const T64VBoardBuffer check[]={{m,sizeof(*m)},{s,sizeof(*s)}};
    if(!t64v_board_buffers_disjoint(check,2))return -1;
    m->visible=0;
    if(!valid(m->texture))return -1;
    const uint8_t *src=NULL;uint32_t a=s->display_guest;
    if(!a)return 1;
    const T64VBootRenderM593 *g=&s->render;
    if(g->selector>1||!g->slot_address[0]||!g->slot_address[1]||
       g->slot_address[0]==g->slot_address[1]||
       (g->scratch_address&&(g->scratch_address==g->slot_address[0]||g->scratch_address==g->slot_address[1])))return -1;
    for(unsigned i=0;i<2;i++)if(a==g->slot_address[i])src=g->slot[i];
    if(a==g->scratch_address&&g->transition.gate.scratch==a&&g->transition.gate.busy)src=g->scratch;
    if(!src)return -1;
    size_t stride=vita2d_texture_get_stride(m->texture);
    uint8_t *dst=vita2d_texture_get_datap(m->texture);
    const T64VBoardBuffer r[]={{m,sizeof(*m)},{s,sizeof(*s)},{dst,stride*240U}};
    if(!t64v_board_buffers_disjoint(r,3))return -1;
    vita2d_wait_rendering_done();
    /* Opaque background approximation: retain all 5-bit RGB values,
     * ignore 1-bit texture alpha. Point sampling and 4:3 placement. */
    for(unsigned y=0;y<240;y++){
        uint8_t *d=dst+y*stride;
        for(unsigned x=0;x<320;x++){
            unsigned v=((unsigned)src[0]<<8)|src[1];src+=2;
            *d++=expand((v>>11)&31);*d++=expand((v>>6)&31);
            *d++=expand((v>>1)&31);*d++=255;
        }
    }
    m->visible=1;return 0;
}
int t64v_vita_boot_image_draw_m597(const T64VVitaBootImageM597 *m)
{
    if(!m||!m->texture)return -1;
    if(!m->visible)return 1;
    vita2d_draw_texture_scale(m->texture,120.0f,2.0f,2.25f,2.25f);return 0;
}
void t64v_vita_boot_image_close_m597(T64VVitaBootImageM597 *m)
{
    if(!m)return;
    if(m->texture){vita2d_wait_rendering_done();vita2d_free_texture(m->texture);}
    memset(m,0,sizeof(*m));
}
