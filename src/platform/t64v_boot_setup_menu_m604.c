#include "t64v_boot_setup_menu_m604.h"
#include "../../romloader/t64v_board_buffers_internal.h"
#include "../recovered/marked_rows.h"
#include <string.h>
int t64v_boot_setup_surface_m604(const T64VSessionMenuAssetsM566 *font,
    const T64VSetupMenuAssetsM571 *labels,const T64VReadyAssetsM577 *ready,
    const T64VBootWorkerM580 *w,const T64VBootServiceM596 *s,
    uint32_t *scratch,uint32_t *pixels,size_t count)
{
    size_t bytes=T64V_ORIGINAL_MENU_PIXELS*4U;
    const T64VBoardBuffer r[]={{font,sizeof(*font)},{labels,sizeof(*labels)},
        {ready,sizeof(*ready)},{w,sizeof(*w)},{s,sizeof(*s)},{scratch,bytes},{pixels,bytes}};
    if(count<T64V_ORIGINAL_MENU_PIXELS||!t64v_board_buffers_disjoint(r,7))return -1;
    int phase=t64v_read_be16(w->scene+20),stage=t64v_read_be16(w->scene+42);
    if((phase!=6&&phase!=8&&phase!=10)||!s->display_guest)return 1;
    int rc=t64v_boot_background_m604(s,scratch,count);
    if(rc)return rc;
    if(stage==0||stage==1){
        T64VSetupRenderRequestM570 q;
        rc=t64v_original_setup_render_request_m570(w->scene,360,&q);
        if(!rc)rc=t64v_setup_overlay_m604(labels,font,&q,scratch,count);
    }else if(stage==2){
        T64VSettingsRenderM574 q;
        rc=t64v_original_settings_render_m574(w->scene,360,&q);
        if(!rc)rc=t64v_settings_overlay_m604(labels,font,&q,scratch,count);
    }else if(stage==3){
        T64VReadyKeyM577 k;
        rc=t64v_ready_key_m577(w->scene,360,&k);
        if(!rc)rc=t64v_ready_overlay_m604(ready,&k,scratch,count);
    }else return -1;
    if(rc)return rc;
    memcpy(pixels,scratch,bytes);return 0;
}
