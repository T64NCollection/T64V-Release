#include "scene4_original_mode_code.h"
#include <stdint.h>
int32_t t64v_original_scene4_mode_code(uint16_t field64,
    int16_t field38,int16_t field20)
{
    /* Exact original 9-entry 0x8004B0E0 dispatch table. The selector's
     * internal value is limited by the original SLTIU <9 check. */
    static const uint8_t phase_dispatch[9]={0,0,0,1,0,1,1,1,0};
    if(field64>=9U || phase_dispatch[field64]!=0U) {
        if(field20==5 || field20==6)return 12;
        if(field20==7 || field20==8)return 11;
        if(field20==9 || field20==10)return 10;
        return -1;
    }
    if(field38==0)return 2;
    if(field38==1)return 1;
    if(field38==2)return 0;
    if(field38==3)return 9;
    return -1;
}
