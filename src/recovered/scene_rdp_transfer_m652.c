#include "scene_rdp_transfer_m652.h"
#include "../../romloader/t64v_board_buffers_internal.h"
#include <string.h>
#define MAX_BYTES 4096U
#ifdef T64V_STAGED_VIEW_M907
#define STAGED_ARG ,int disposable
static int transfer_m907(const T64VRdpLoadM651 *l,
#else
#define STAGED_ARG
int t64v_rdp_transfer_m652(const T64VRdpLoadM651 *l,
#endif
    int (*read)(void *,uint32_t,void *,size_t),void *ctx,
    uint8_t *out,size_t capacity,T64VRdpTransferM652 *report STAGED_ARG)
{
    const T64VBoardBuffer r[]={{l,sizeof(*l)},{out,capacity},{report,sizeof(*report)}};
    if(!read||!capacity||!t64v_board_buffers_disjoint(r,3))return -1;
    unsigned kind=l->load_op>>24,size=(l->image_op>>19)&3U,bits=4U<<size;
    if((l->image_op>>24)!=0xfdU||(l->tile_op>>24)!=0xf5U||
       (kind!=0xf0U&&((l->tile_op>>19)&3U)!=size)||((l->tile_arg^l->load_arg)&0x07000000U)||
       l->image_address<0x80000000U||l->image_address>=0x80400000U)return -1;
    T64VRdpTransferM652 n={.address=l->image_address,.format=(l->image_op>>21)&7U,.size=size,.kind=kind,.rows=1};
    if(kind==0xf0U){
        if(size!=2)return -1;
        n.row_bytes=2U*(((l->load_arg>>14)&1023U)+1U);
    }else if(kind==0xf3U){
        /* Current source block loads use zero ULS/ULT; do not guess
           at nonzero block-origin addressing. */
        if(l->load_op&0xffffffU)return -1;
        n.row_bytes=((((l->load_arg>>12)&4095U)+1U)*bits+7U)/8U;
    }else if(kind==0xf4U){
        unsigned x0=(l->load_op>>12)&4095U,y0=l->load_op&4095U;
        unsigned x1=(l->load_arg>>12)&4095U,y1=l->load_arg&4095U,w=(l->image_op&4095U)+1U;
        if((x0|x1|y0|y1)&3U||x1<x0||y1<y0||x1/4U>=w)return -1;
        x0/=4;y0/=4;x1/=4;y1/=4;
        if((x0*bits)%8U||(w*bits)%8U)return -1;
        n.source_stride=w*bits/8U;
        n.row_bytes=((x1-x0+1U)*bits+7U)/8U;n.rows=y1-y0+1U;
        uint64_t address=(uint64_t)n.address+(uint64_t)y0*n.source_stride+x0*bits/8U;
        if(address>=0x80400000U)return -1;
        n.address=(uint32_t)address;
    }else return -1;
    if(!n.source_stride)n.source_stride=n.row_bytes;
    if(!n.row_bytes||n.rows>MAX_BYTES/n.row_bytes)return -1;
    n.requested_bytes=n.rows*n.row_bytes;n.bytes=n.requested_bytes;
    if(capacity<n.requested_bytes||
       (uint64_t)n.address+(uint64_t)(n.rows-1U)*n.source_stride+n.row_bytes>0x80400000U)return -1;
#ifdef T64V_STAGED_VIEW_M907
    uint8_t scratch[MAX_BYTES],*data=disposable?out:scratch;
    /* TLUT probes write only within the real destination capacity;
     * the requested-size check above holds even for failed probes. */
#else
    uint8_t data[MAX_BYTES];
#endif
    if(kind==0xf0U){
        /* Binary search an even-byte prefix of the published source
           region. Reader refusal never authorizes invented entries. */
        unsigned low=0,high=n.row_bytes/2U;
        while(low<high){
            unsigned mid=(low+high+1U)/2U;
            if(!read(ctx,n.address,data,2U*mid))low=mid;else high=mid-1U;
        }
        if(!low||read(ctx,n.address,data,2U*low))return -1;
        n.bytes=2U*low;
    }else{
        for(unsigned y=0;y<n.rows;y++)if(read(ctx,n.address+y*n.source_stride,data+y*n.row_bytes,n.row_bytes))return -1;
    }
#ifdef T64V_STAGED_VIEW_M907
    if(!disposable)memcpy(out,data,n.bytes);
    *report=n;return 0;
#else
    memcpy(out,data,n.bytes);*report=n;return 0;
#endif
}

#ifdef T64V_STAGED_VIEW_M907
int t64v_rdp_transfer_m652(const T64VRdpLoadM651 *l,
    int (*read)(void *,uint32_t,void *,size_t),void *ctx,
    uint8_t *out,size_t capacity,T64VRdpTransferM652 *report)
{
    return transfer_m907(l,read,ctx,out,capacity,report,0);
}
int t64v_rdp_transfer_staged_m907(const T64VRdpLoadM651 *l,
    int (*read)(void *,uint32_t,void *,size_t),void *ctx,
    uint8_t *out,size_t capacity,T64VRdpTransferM652 *report)
{
    return transfer_m907(l,read,ctx,out,capacity,report,1);
}
#endif
