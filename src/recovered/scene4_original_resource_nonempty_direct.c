#include "scene4_original_resource_nonempty_direct.h"
#include "scene4_original_resource_string.h"
#include <stdint.h>
#include <stddef.h>

int t64v_original_scene4_resource_nonempty_direct(
    const uint8_t *string,size_t capacity,
    uint32_t second_argument,uint32_t third_argument,
    uint32_t packed_fourth_argument,
    T64VOriginalResourceNonemptyTail *result)
{
    size_t count;
    uint32_t multiplier,high_byte,total,mode,half,base;
    T64VOriginalResourceNonemptyTail staged;
    if(result==NULL ||
       t64v_original_scene4_resource_strlen(string,capacity,&count)!=0 ||
       count==0U || count>UINT32_MAX)return -1;
    /* Original MIPS source 0x8001C8E8..0x8001C8FC. When this
     * multiplier is zero the function instead parses the entire
     * character string through resident N64 tables; defer that path. */
    multiplier=(packed_fourth_argument>>16)&UINT32_C(255);
    if(multiplier==0U)return -1;
    high_byte=(packed_fourth_argument>>24)&UINT32_C(255);
    /* MIPS MULTU/MFLO, ADDU: all calculations wrap at 32 bits. */
    total=(uint32_t)count*multiplier+
          ((uint32_t)count-UINT32_C(1))*high_byte;
    mode=packed_fourth_argument&UINT32_C(3);
    base=second_argument;
    if(mode==0U)base-=total;
    else if(mode==2U || mode==3U) {
        /* MIPS BGEZ chooses SRA(total,1) for positive values and
         * SRA(total+1,1) for negative. Explicit sign extension avoids
         * implementation-dependent signed-shift behavior. */
        half=total;
        if((half&UINT32_C(0x80000000))!=0U)half++;
        half=(half>>1)|(half&UINT32_C(0x80000000));
        base-=half;
    }
    /* M319 verified final original source writes both output words.
     * Atomic on rejection: local stage commits only after success. */
    if(t64v_original_scene4_resource_nonempty_tail(
           base,total,third_argument,&staged)!=0)return -1;
    *result=staged;
    return 0;
}
