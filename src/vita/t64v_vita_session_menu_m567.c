#include "t64v_vita_session_menu_m567.h"
#include "../platform/t64v_menu_surface_upload_m442.h"
#include "../../romloader/t64v_board_buffers_internal.h"
#include <string.h>
static int valid_texture(const vita2d_texture *t)
{
    return t&&vita2d_texture_get_width(t)==320U&&vita2d_texture_get_height(t)==240U&&
        vita2d_texture_get_format(t)==SCE_GXM_TEXTURE_FORMAT_A8B8G8R8&&
        vita2d_texture_get_stride(t)>=320U*4U&&
        vita2d_texture_get_stride(t)<=UINT32_MAX/240U&&vita2d_texture_get_datap(t);
}
int t64v_vita_session_menu_init_m567(T64VVitaSessionMenuM567 *m,
    const T64VSessionMenuAssetsM566 *a,uint32_t *scratch,uint32_t *pixels,size_t count,uint32_t bg)
{
    if(!m||!a||!scratch||!pixels||!a->ready||m->texture||count<T64V_ORIGINAL_MENU_PIXELS||
       count>SIZE_MAX/sizeof(*pixels)||(bg>>24)!=255U)return -1;
    const T64VBoardBuffer r[]={{m,sizeof(*m)},{a,sizeof(*a)},
        {scratch,count*sizeof(*scratch)},{pixels,count*sizeof(*pixels)}};
    if(!t64v_board_buffers_disjoint(r,4))return -1;
    vita2d_texture *t=vita2d_create_empty_texture(320,240);
    if(!valid_texture(t)){if(t)vita2d_free_texture(t);return -1;}
    vita2d_texture_set_filters(t,SCE_GXM_TEXTURE_FILTER_POINT,SCE_GXM_TEXTURE_FILTER_POINT);
    *m=(T64VVitaSessionMenuM567){.assets=a,.scratch=scratch,.pixels=pixels,
        .capacity=count,.texture=t,.background=bg};
    return 0;
}
int t64v_vita_session_menu_setup_m572(T64VVitaSessionMenuM567 *m,const T64VSetupMenuAssetsM571 *a)
{
    if(!m||!m->texture||!m->assets||m->capacity>SIZE_MAX/sizeof(*m->pixels))return -1;
    const T64VBoardBuffer r[]={{m,sizeof(*m)},{a,a?sizeof(*a):0},{m->assets,sizeof(*m->assets)},
        {m->scratch,m->capacity*sizeof(*m->scratch)},{m->pixels,m->capacity*sizeof(*m->pixels)},
        {m->ready_assets,m->ready_assets?sizeof(*m->ready_assets):0}};
    if(!t64v_board_buffers_disjoint(r,6)||(a&&!a->ready))return -1;
    m->setup_assets=a;m->setup_cache.ready=m->settings_cache.ready=0;
    if(m->family==2||m->family==3){m->family=0;m->uploaded=0;m->visible=0;}
    return 0;
}
int t64v_vita_session_menu_ready_m578(T64VVitaSessionMenuM567 *m,const T64VReadyAssetsM577 *a)
{
    if(!m||!m->texture||!m->assets||m->capacity>SIZE_MAX/sizeof(*m->pixels))return -1;
    const T64VBoardBuffer r[]={{m,sizeof(*m)},{a,a?sizeof(*a):0},{m->assets,sizeof(*m->assets)},
        {m->scratch,m->capacity*sizeof(*m->scratch)},{m->pixels,m->capacity*sizeof(*m->pixels)},
        {m->setup_assets,m->setup_assets?sizeof(*m->setup_assets):0}};
    if(!t64v_board_buffers_disjoint(r,6)||(a&&!a->ready))return -1;
    m->ready_assets=a;m->ready_cache.ready=0;
    if(m->family==4){m->family=0;m->uploaded=0;m->visible=0;}
    return 0;
}
void t64v_vita_session_menu_close_m567(T64VVitaSessionMenuM567 *m)
{
    if(!m)return;
    if(m->texture){vita2d_wait_rendering_done();vita2d_free_texture(m->texture);}
    memset(m,0,sizeof(*m));
}
int t64v_vita_session_menu_prepare_m567(void *context,const T64VMultiFrameM505 *f)
{
    T64VVitaSessionMenuM567 *m=context;
    if(!m||!f||!m->assets||!m->scratch||!m->pixels||
       m->capacity<T64V_ORIGINAL_MENU_PIXELS||m->capacity>SIZE_MAX/sizeof(*m->pixels))return -1;
    const T64VBoardBuffer regions[]={{m,sizeof(*m)},{f,sizeof(*f)},
        {m->assets,sizeof(*m->assets)},{m->setup_assets,m->setup_assets?sizeof(*m->setup_assets):0},
        {m->scratch,m->capacity*sizeof(*m->scratch)},
        {m->pixels,m->capacity*sizeof(*m->pixels)},
        {m->ready_assets,m->ready_assets?sizeof(*m->ready_assets):0}};
    if(!t64v_board_buffers_disjoint(regions,7))return -1;
    m->visible=0;
    if(!valid_texture(m->texture))return -1;
    T64VSessionMenuKeyM566 key;
    T64VSetupRenderRequestM570 setup;
    T64VSettingsRenderM574 settings;
    T64VReadyKeyM577 ready;
    unsigned family=0;
    if(!t64v_session_menu_key_m566(f,&key))family=1;
    else if(m->setup_assets&&f->worker.stop_pc==0x8001FD18U&&
            !t64v_original_setup_render_request_m570(f->setup.scene,sizeof(f->setup.scene),&setup))family=2;
    else if(m->setup_assets&&f->worker.stop_pc==0x8001FD18U&&
            !t64v_original_settings_render_m574(f->setup.scene,sizeof(f->setup.scene),&settings))family=3;
    else if(m->ready_assets&&f->worker.stop_pc==0x8001FD18U&&
            !t64v_ready_key_m577(f->setup.scene,sizeof(f->setup.scene),&ready))family=4;
    else return 1;
    if(family!=m->family){
        m->cache.ready=m->setup_cache.ready=m->settings_cache.ready=m->ready_cache.ready=0;m->uploaded=0;
    }
    int rc=family==1?t64v_session_menu_surface_m566(m->assets,&key,m->background,
        m->scratch,m->pixels,m->capacity,&m->cache):
        family==2?t64v_setup_menu_surface_m571(m->setup_assets,m->assets,&setup,m->background,
        m->scratch,m->pixels,m->capacity,&m->setup_cache):
        family==3?t64v_settings_menu_surface_m575(m->setup_assets,m->assets,&settings,m->background,
        m->scratch,m->pixels,m->capacity,&m->settings_cache):
        t64v_ready_surface_m577(m->ready_assets,&ready,m->background,
        m->scratch,m->pixels,m->capacity,&m->ready_cache);
    if(rc<0){m->uploaded=0;m->family=0;m->cache.ready=m->setup_cache.ready=m->settings_cache.ready=m->ready_cache.ready=0;return -1;}
    m->family=family;
    if(!rc||!m->uploaded){
        m->uploaded=0;
        vita2d_wait_rendering_done();
        size_t stride=vita2d_texture_get_stride(m->texture);
        if(t64v_menu_surface_upload_m442(vita2d_texture_get_datap(m->texture),
               stride*240U,stride,m->pixels,m->capacity,320,320,240))return -1;
        m->uploaded=1;
    }
    m->visible=1;return 0;
}
int t64v_vita_session_menu_draw_m567(void *context)
{
    T64VVitaSessionMenuM567 *m=context;
    if(!m||!m->texture)return -1;
    if(!m->visible||!m->uploaded)return 1;
    /* 320x240 source at 2.25x => 720x540, centered on Vita 960x544.
     * Developer placement, not original N64 output scaling. */
    vita2d_draw_texture_scale(m->texture,120.0f,2.0f,2.25f,2.25f);
    return 0;
}

T64VSessionPresenterM568 t64v_vita_session_menu_presenter_m568(T64VVitaSessionMenuM567 *m)
{
    return (T64VSessionPresenterM568){m,sizeof(*m),t64v_vita_session_menu_prepare_m567,
        t64v_vita_session_menu_draw_m567};
}
