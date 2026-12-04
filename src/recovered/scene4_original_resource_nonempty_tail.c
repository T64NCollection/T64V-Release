#include "scene4_original_resource_nonempty_tail.h"
#include <stddef.h>
int t64v_original_scene4_resource_nonempty_tail(uint32_t base,
    uint32_t adjustment,uint32_t third_argument,
    T64VOriginalResourceNonemptyTail *result)
{
    T64VOriginalResourceNonemptyTail next;
    if(result==NULL)return -1;
    next.word0=(base<<16)+third_argument+UINT32_C(3);
    next.word1=(adjustment<<16)+UINT32_C(13);
    *result=next;
    return 0;
}
