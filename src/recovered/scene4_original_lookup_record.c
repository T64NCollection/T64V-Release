#include "scene4_original_lookup_record.h"
#include <stddef.h>
static uint32_t be32(const uint8_t *p)
{
    return ((uint32_t)p[0]<<24)|((uint32_t)p[1]<<16)|
           ((uint32_t)p[2]<<8)|(uint32_t)p[3];
}
static int16_t be16s(const uint8_t *p)
{
    uint32_t v=((uint32_t)p[0]<<8)|p[1];
    return (int16_t)(v<32768U?(int32_t)v:(int32_t)v-65536);
}
int t64v_original_scene4_lookup_record(const uint8_t *table,
    size_t bytes,uint32_t index,T64VOriginalLookupRecord *result)
{
    T64VOriginalLookupRecord next={0};
    size_t count=0U;
    if(table==NULL || result==NULL || bytes<16U)return -1;
    /* Stop at first zero word. Unlike original unbounded N64 guest RAM,
     * never read past the caller's bounded table. */
    while(count<bytes/16U && be32(table+count*16U)!=0U)count++;
    if(count==bytes/16U)return -1; /* Missing sentinel. */
    if(count>UINT32_MAX)return -1;
    next.count=(uint32_t)count;
    if(index>=count) {
        next.error_word=UINT32_C(0x04000400);
        next.zero_word=0U;
    } else {
        const uint8_t *p=table+(size_t)index*16U;
        next.resource_word=be32(p);
        next.param4=be16s(p+4U);
        next.param6=be16s(p+6U);
        next.param8=be32(p+8U);
        next.selected=1;
    }
    *result=next;
    return 0;
}
