#include "scene4_original_resource_nonempty_table.h"
#include "scene4_original_resource_string.h"
#include <stdint.h>
#include <stddef.h>

int t64v_original_scene4_resource_nonempty_table(
    const uint8_t *string,size_t capacity,
    const uint8_t *selectors,size_t selectors_count,
    const uint8_t *widths,size_t widths_count,
    uint32_t second_argument,uint32_t third_argument,
    uint32_t packed_fourth_argument,
    T64VOriginalResourceNonemptyTail *result)
{
    size_t count,i;
    uint32_t sum=0U,high_byte,mode,base,half;
    T64VOriginalResourceNonemptyTail staged;
    if(result==NULL || selectors==NULL || widths==NULL ||
       selectors_count<128U ||
       t64v_original_scene4_resource_strlen(string,capacity,&count)!=0 ||
       count==0U || count>UINT32_MAX ||
       ((packed_fourth_argument>>16)&UINT32_C(255))!=0U)return -1;
    /* Source MIPS 0x8001C990..0x8001C9C0: bytes >=128 are mapped
     * through selector[0], otherwise selector[byte]. Every character
     * contributes original table width and the packed high byte. */
    for(i=0;i<count;i++) {
        const uint32_t char_index=string[i]<128U?string[i]:0U;
        const uint32_t mapped_index=selectors[char_index];
        if(mapped_index>=widths_count)return -1;
        sum+=widths[mapped_index];
    }
    /* Original c9c0 adds high_byte once for EACH character, and
     * c9cc subtracts one in the branch delay slot. */
    high_byte=(packed_fourth_argument>>24)&UINT32_C(255);
    sum+=((uint32_t)count-UINT32_C(1))*high_byte;
    base=second_argument;
    mode=packed_fourth_argument&UINT32_C(3);
    if(mode==0U)base-=sum;
    else if(mode==2U || mode==3U) {
        /* Unlike direct-multiplier BGEZ rounding, the TABLE branch
         * uses an unconditional signed SRA1 (floor for negatives).
         * Explicit sign bit avoids implementation-defined C shifts. */
        half=(sum>>1)|(sum&UINT32_C(0x80000000));
        base-=half;
    }
    if(t64v_original_scene4_resource_nonempty_tail(
           base,sum,third_argument,&staged)!=0)return -1;
    *result=staged;
    return 0;
}
