#include "alternate_atlas_lz_stream.h"
#include <stdint.h>
/* Decode twice: first validate the entire compressed token sequence without
 * writing, then emit. Malformed streams never partially modify caller output. */
static int decode_pass(const uint8_t *stream,size_t stream_bytes,
    uint8_t *decoded,size_t total,unsigned mask,unsigned shift,int emit)
{
    size_t pos=8U,out=0U;
    while(out<total) {
        unsigned flags,bit;
        if(pos>=stream_bytes)return -1;
        flags=stream[pos++];
        for(bit=128U;bit!=0U && out<total;bit>>=1U) {
            if((flags&bit)==0U) {
                if(pos>=stream_bytes)return -1;
                if(emit)decoded[4U+out]=stream[pos];
                ++pos;++out;
            } else {
                unsigned x,y;size_t length,distance,j;
                if(stream_bytes-pos<2U)return -1;
                x=stream[pos++];y=stream[pos++];
                length=(x&mask)+3U;
                distance=(((size_t)(x&(~mask&255U)))<<shift)+y+1U;
                if(distance>out || length>total-out)return -1;
                if(emit)for(j=0U;j<length;++j)
                    decoded[4U+out+j]=decoded[4U+out+j-distance];
                out+=length;
            }
        }
    }
    return 0;
}
int t64v_alternate_atlas_lz_stream(const uint8_t *stream,size_t stream_bytes,
    uint8_t *decoded,size_t decoded_capacity,size_t *decoded_bytes)
{
    size_t total;
    unsigned shift,mask;
    uintptr_t a,b;
    if(stream==0 || decoded==0 || decoded_bytes==0 || stream_bytes<8U ||
       stream[0]<1U || stream[0]>7U || decoded_capacity<4U)return -1;
    total=((size_t)stream[1]<<16)|((size_t)stream[2]<<8)|stream[3];
    if(total==0U || total>decoded_capacity-4U)return -1;
    a=(uintptr_t)stream;b=(uintptr_t)decoded;
    /* Subtraction-based overlap check avoids overflow in pointer-end sums. */
    if((a<=b && b-a<stream_bytes) ||
       (b<a && a-b<decoded_capacity))return -1;
    shift=8U-stream[0];mask=255U>>shift;
    if(decode_pass(stream,stream_bytes,decoded,total,mask,shift,0)!=0)return -1;
    decoded[0]=stream[4];decoded[1]=stream[5];
    decoded[2]=stream[6];decoded[3]=stream[7];
    /* Preflight guarantees all token spans and backrefs are valid. */
    (void)decode_pass(stream,stream_bytes,decoded,total,mask,shift,1);
    *decoded_bytes=total+4U;
    return 0;
}
