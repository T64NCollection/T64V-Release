#include "t64v_vita_boot_setup_m604.h"
#include "../../romloader/t64v_board_buffers_internal.h"
#include "../platform/t64v_menu_surface_upload_m442.h"
int t64v_vita_boot_setup_prepare_m604(T64VVitaBootImageM597 *m,
    const T64VSessionMenuAssetsM566 *font,const T64VSetupMenuAssetsM571 *labels,
    const T64VReadyAssetsM577 *ready,const T64VBootWorkerM580 *w,
    const T64VBootServiceM596 *s,uint32_t *scratch,uint32_t *pixels,size_t count)
{
    if(count<T64V_ORIGINAL_MENU_PIXELS||count>SIZE_MAX/sizeof(*pixels))return -1;
    size_t bytes=count*sizeof(*pixels);
    const T64VBoardBuffer r[]={{m,sizeof(*m)},{font,sizeof(*font)},{labels,sizeof(*labels)},
        {ready,sizeof(*ready)},{w,sizeof(*w)},{s,sizeof(*s)},{scratch,bytes},{pixels,bytes}};
    if(!t64v_board_buffers_disjoint(r,8))return -1;
    m->visible=0;vita2d_texture *t=m->texture;
    if(!t||vita2d_texture_get_width(t)!=320||vita2d_texture_get_height(t)!=240||
        vita2d_texture_get_format(t)!=SCE_GXM_TEXTURE_FORMAT_A8B8G8R8)return -1;
    size_t stride=vita2d_texture_get_stride(t);
    if(stride<1280||stride>UINT32_MAX/240U)return -1;
    void *dst=vita2d_texture_get_datap(t);
    const T64VBoardBuffer both[]={{dst,stride*240U},{m,sizeof(*m)},{font,sizeof(*font)},
        {labels,sizeof(*labels)},{ready,sizeof(*ready)},{w,sizeof(*w)},
        {s,sizeof(*s)},{scratch,bytes},{pixels,bytes}};
    if(!t64v_board_buffers_disjoint(both,9))return -1;
    int rc=t64v_boot_setup_surface_m604(font,labels,ready,w,s,scratch,pixels,count);
    if(rc)return rc;
    vita2d_wait_rendering_done();
    if(t64v_menu_surface_upload_m442(dst,stride*240U,stride,pixels,count,320,320,240))return -1;
    m->visible=1;return 0;
}
