#include "scene_mode_backdrop_m628.h"
#include "marked_rows.h"
int t64v_mode_backdrop_m628(const uint8_t *scene,size_t n,uint32_t cursor,uint32_t backdrop,T64VModeBackdropM628 *out)
{
    if(!scene||!out||n<360||t64v_read_be16(scene+20)!=4||
       (cursor&7U)||cursor>UINT32_MAX-40U||(backdrop&7U)||backdrop<0x80270800U||backdrop>=0x80400000U)return -1;
    T64VModeBackdropM628 r={{0x06000000U,0x80046a98U,0xe437c2c4U,0x0018414cU,
        0xb4000000U,0,0xb3000000U,0,0x06000000U,backdrop},cursor+40};
    *out=r;return 0;
}
