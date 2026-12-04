#include "scene_title_request_m626.h"
#include "marked_rows.h"
int t64v_title_request_m626(const uint8_t *scene,size_t n,T64VTitleRequestM626 *out)
{
    if(!scene||!out||n<360||t64v_read_be16(scene+20)!=3)return -1;
    T64VTitleRequestM626 r={0};
    if(scene[328])r=(T64VTitleRequestM626){1,0x80046b58U,255,1,0};
    *out=r;return 0;
}
