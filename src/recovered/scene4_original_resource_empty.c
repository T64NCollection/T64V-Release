#include "scene4_original_resource_empty.h"
#include <stddef.h>
int t64v_original_scene4_resource_empty(uint32_t second_argument,
    uint32_t third_argument,T64VOriginalResourceEmpty *result)
{
    T64VOriginalResourceEmpty n;
    if(result==NULL)return -1;
    n.word0=(second_argument<<16)+third_argument;
    n.word1=0U;
    *result=n;
    return 0;
}
