#include "render_record_alpha.h"

uint32_t t64v_original_render_record_alpha(
    uint32_t rgba, uint8_t factor,
    uint32_t selection_mask, uint32_t record_index)
{
    uint32_t alpha=((uint32_t)factor*(rgba&UINT32_C(255))
                    +UINT32_C(127))/UINT32_C(255);
    uint32_t selected=selection_mask&
                      (UINT32_C(1)<<(record_index&UINT32_C(31)));
    if(selected==0U)alpha=(alpha+UINT32_C(1))/UINT32_C(3);
    return (rgba&UINT32_C(0xFFFFFF00))+alpha;
}
