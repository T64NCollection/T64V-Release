#include "scene4_render_request.h"
#include "scene4_primitive_alpha.h"

int t64v_original_scene4_render_request(
    uint32_t display_list,
    uint16_t scene_halfword,
    int16_t scene_initializer,
    int16_t scene_parameter,
    T64VOriginalScene4RenderRequest *out)
{
    if(!out)return -1;
    out->display_list=display_list;
    out->alpha=t64v_scene4_primitive_alpha(scene_halfword);
    if(scene_halfword==0) {
        out->records_table=UINT32_C(0x80046B78);
        out->selection_mask=1;
        out->selected_index=0;
    } else {
        out->records_table=UINT32_C(0x80046B98);
        out->selection_mask=(int32_t)scene_initializer;
        out->selected_index=(int32_t)scene_parameter+1;
    }
    return 0;
}
