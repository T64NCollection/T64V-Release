#include "scene4_original_resource_string.h"
#include <stddef.h>
int t64v_original_scene4_resource_strlen(const uint8_t *data,
    size_t length,size_t *out_count)
{
    size_t i;
    if(data==NULL || out_count==NULL)return -1;
    for(i=0;i<length;i++) {
        if(data[i]==0U){*out_count=i;return 0;}
    }
    return -1;
}
