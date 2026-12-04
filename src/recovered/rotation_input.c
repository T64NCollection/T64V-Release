#include "rotation_input.h"
int32_t t64v_rotation_input_delta(uint16_t rotation_bits,
                                   uint8_t reverse_rotation) {
    int32_t delta=0;
    if((rotation_bits&0x4000U)!=0U) delta=2;
    if((rotation_bits&0x8000U)!=0U) delta-=2;
    if(reverse_rotation!=0U)delta=-delta;
    return delta;
}
