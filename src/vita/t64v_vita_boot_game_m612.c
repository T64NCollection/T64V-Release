#include "t64v_vita_boot_game_m612.h"
#include "../../romloader/t64v_board_buffers_internal.h"
#include <string.h>
int t64v_vita_boot_game_init_m612(T64VVitaBootGameM612 *m)
{
    if(!m||m->image.texture)return -1;
    T64VVitaBootGameM612 n={0};
    if(t64v_vita_boot_image_init_m597(&n.image))return -1;
    *m=n;return 0;
}
int t64v_vita_boot_game_prepare_m612(T64VVitaBootGameM612 *m,T64VRom *rom,
    const T64VMultiFrameM505 *f,const T64VBootServiceM596 *s,
    int first,int rows,int active,T64VSessionRectsM557 *scratch)
{
    if(!rom)return -1;
    const T64VBoardBuffer r[]={{m,sizeof(*m)},{rom,sizeof(*rom)},{rom->cache,rom->cache_size},
        {f,sizeof(*f)},{s,sizeof(*s)},{scratch,sizeof(*scratch)}};
    if(!t64v_board_buffers_disjoint(r,6))return -1;
    m->visible=0;m->prepared=NULL;m->image.visible=0;
    if(!m->image.texture)return -1;
    T64VSessionViewM552 view;
    if(t64v_session_view_m552(rom,f,&view))return -1;
    if(t64v_session_rects_m557(&view,first,rows,active,scratch))return -1;
    int rc=t64v_vita_boot_image_prepare_m597(&m->image,s);
    if(rc)return rc;
    m->prepared=scratch;m->visible=1;return 0;
}
int t64v_vita_boot_game_draw_m612(const T64VVitaBootGameM612 *m)
{
    if(!m||!m->image.texture)return -1;
    if(!m->visible)return 1;
    if(!m->prepared||m->prepared->count>T64V_SESSION_RECT_CAP)return -1;
    int rc=t64v_vita_boot_image_draw_m597(&m->image);
    if(rc)return rc;
    for(size_t i=0;i<m->prepared->count;i++){
        const T64VGpuPlayRect *r=&m->prepared->rects[i];
        vita2d_draw_rectangle((float)r->x,(float)r->y,(float)r->w,(float)r->h,r->color);
    }
    return 0;
}
void t64v_vita_boot_game_close_m612(T64VVitaBootGameM612 *m)
{
    if(!m)return;
    t64v_vita_boot_image_close_m597(&m->image);memset(m,0,sizeof(*m));
}
