#include "scene4_original_resource_eval.h"
#include "scene4_original_resource_empty.h"
#include "scene4_original_resource_nonempty_direct.h"
#include "scene4_original_resource_nonempty_table.h"
#include "scene4_original_resource_string.h"
#include <stdint.h>
#include <stddef.h>

int t64v_original_scene4_resource_eval(
    const uint8_t *string,size_t capacity,
    const uint8_t *selectors,size_t selectors_count,
    const uint8_t *widths,size_t widths_count,
    uint32_t second_argument,uint32_t third_argument,
    uint32_t packed_fourth_argument,
    T64VOriginalResourceNonemptyTail *result)
{
    size_t count;
    T64VOriginalResourceNonemptyTail next;
    T64VOriginalResourceEmpty empty;
    int status;
    if(result==NULL ||
       t64v_original_scene4_resource_strlen(string,capacity,&count)!=0 ||
       count>UINT32_MAX)return -1;
    if(count==0U) {
        /* Source leaf empty-string branch ignores fourth argument
         * and never reads the 0x80046910/0x80046990 tables. */
        if(t64v_original_scene4_resource_empty(
                second_argument,third_argument,&empty)!=0)return -1;
        next.word0=empty.word0;
        next.word1=empty.word1;
    } else if(((packed_fourth_argument>>16)&UINT32_C(255))!=0U) {
        status=t64v_original_scene4_resource_nonempty_direct(
            string,capacity,second_argument,third_argument,
            packed_fourth_argument,&next);
        if(status!=0)return -1;
    } else {
        status=t64v_original_scene4_resource_nonempty_table(
            string,capacity,selectors,selectors_count,widths,widths_count,
            second_argument,third_argument,packed_fourth_argument,&next);
        if(status!=0)return -1;
    }
    *result=next;
    return 0;
}
