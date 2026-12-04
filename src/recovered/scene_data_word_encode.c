#include "scene_data_word_encode.h"
#include "scene_data_word_transform.h"
#include <stddef.h>
#include <stdint.h>

int t64v_scene_data_word_encode(uint32_t *encoded,
    const uint32_t *decoded,uint32_t length_bytes,uint32_t capacity_words)
{
    uint32_t count,previous,i;
    uintptr_t out,in,length;
    if(encoded==NULL || decoded==NULL || length_bytes>2292U)return -1;
    count=(length_bytes+3U)>>2;
    if(count>capacity_words)return -1;
    out=(uintptr_t)encoded;
    in=(uintptr_t)decoded;
    if((out&3U)!=0U || (in&3U)!=0U)return -1;
    length=(uintptr_t)count*sizeof(uint32_t);
    if(length!=0U &&
       (out>UINTPTR_MAX-length || in>UINTPTR_MAX-length ||
        (out<in+length && in<out+length)))return -1;
    /* Source 0x8000CEDC calls the same original 0x8000CDF0 seed. */
    previous=t64v_original_scene_data_seed(length_bytes);
    for(i=0;i<count;i++) {
        uint32_t word=~((decoded[i]^previous)+i);
        encoded[i]=word;
        previous=word;
    }
    return 0;
}
