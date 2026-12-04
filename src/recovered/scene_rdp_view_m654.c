#include "scene_rdp_view_m654.h"
#include "../../romloader/t64v_board_buffers_internal.h"
#include <string.h>
#ifdef T64V_STAGED_VIEW_M907
static int view_m907(const T64VRdpRectM651 *q,int (*read)(void *,uint32_t,void *,size_t),void *ctx,T64VRdpViewM654 *out,int disposable)
#else
int t64v_rdp_view_m654(const T64VRdpRectM651 *q,int (*read)(void *,uint32_t,void *,size_t),void *ctx,T64VRdpViewM654 *out)
#endif
{
    const T64VBoardBuffer rr[]={{q,sizeof(*q)},{out,sizeof(*out)}};
    if(!read||!t64v_board_buffers_disjoint(rr,2))return -1;
    unsigned format=(q->tile_op>>21)&7U,size=(q->tile_op>>19)&3U;
    /* Original lists use RGBA8 tile format with RGBA16 TLUT enabled.
       The 8-bit texels are indices, not direct RGBA components. */
    if(format==0&&size==1&&(q->mode_high&0xc000U)==0x8000U)format=2;
    if((q->tile_op>>24)!=0xf5U||(q->size_op>>24)!=0xf2U||
       !((format==0&&size==2)||(format==2&&size==1)))return -1;
    unsigned s0=(q->size_op>>12)&4095U,t0=q->size_op&4095U;
    unsigned s1=(q->size_arg>>12)&4095U,t1=q->size_arg&4095U;
    if((s0|t0|s1|t1)&3U||s1<s0||t1<t0)return -1;
#ifdef T64V_STAGED_VIEW_M907
    T64VRdpViewM654 local,*target=disposable?out:&local;
    if(!disposable)memset(target,0,sizeof(*target));
    target->width=(s1-s0)/4U+1U;target->height=(t1-t0)/4U+1U;target->format=format;
    target->tile_arg=q->tile_arg;target->origin_s=s0/4U;target->origin_t=t0/4U;
    target->palette_bytes=0;
#define v (*target)
    int (*transfer)(const T64VRdpLoadM651 *,int (*)(void *,uint32_t,void *,size_t),void *,uint8_t *,size_t,T64VRdpTransferM652 *)=
        disposable?t64v_rdp_transfer_staged_m907:t64v_rdp_transfer_m652;
#else
    T64VRdpViewM654 v={.width=(s1-s0)/4U+1U,.height=(t1-t0)/4U+1U,.format=format,
        .tile_arg=q->tile_arg,.origin_s=s0/4U,.origin_t=t0/4U};
#define transfer t64v_rdp_transfer_m652
#endif
    T64VRdpTransferM652 tr;
    if(transfer(&q->texture,read,ctx,v.data,sizeof(v.data),&tr))return -1;
    v.bytes=tr.bytes;v.stride=tr.kind==0xf4U?tr.row_bytes:((q->tile_op>>9)&511U)*8U;
    unsigned row=v.width*(format==0?2U:1U);
    if(!v.stride||v.stride<row||(uint64_t)(v.height-1U)*v.stride+row>v.bytes)return -1;
    if(format==2){
        if((q->mode_high&0xc000U)!=0x8000U||
           transfer(&q->palette,read,ctx,v.palette,sizeof(v.palette),&tr)||tr.kind!=0xf0U)return -1;
        v.palette_bytes=tr.bytes;
    }
#ifdef T64V_STAGED_VIEW_M907
    if(!disposable)*out=v;
#undef v
#else
    *out=v;
#undef transfer
#endif
    return 0;
}
#ifdef T64V_STAGED_VIEW_M907
int t64v_rdp_view_m654(const T64VRdpRectM651 *q,int (*read)(void *,uint32_t,void *,size_t),void *ctx,T64VRdpViewM654 *out)
{
    return view_m907(q,read,ctx,out,0);
}
int t64v_rdp_view_staged_m907(const T64VRdpRectM651 *q,int (*read)(void *,uint32_t,void *,size_t),void *ctx,T64VRdpViewM654 *out)
{
    return view_m907(q,read,ctx,out,1);
}
#endif
static int32_t floor_shift(int32_t x,unsigned shift)
{
    int32_t d=(int32_t)(1U<<shift);
    return x>=0?x/d:-1-(-(x+1))/d;
}
static int coord(int32_t q,unsigned extent,unsigned origin,unsigned mode,unsigned mask,unsigned shift)
{
    int64_t p=shift<=10?floor_shift(q,shift):(int64_t)q*(1U<<(16U-shift));
    /* Input is signed 10.5 texel coordinate; tile bounds are 10.2. */
    p-=32*(int64_t)origin;
    int64_t x=p>=0?p/32:-1-(-(p+1))/32;
    if(mode&2U){if(x<0)x=0;if(x>=extent)x=extent-1U;}
    if(mask){
        int64_t span=INT64_C(1)<<mask,period=(mode&1U)?span*2:span;
        x=(int64_t)((uint64_t)x&((uint64_t)period-1U));
        if((mode&1U)&&x>=span)x=period-1-x;
    }
    if(x<0||x>=extent)return -1;
    return (int)x;
}
int t64v_rdp_texel_m654(const T64VRdpViewM654 *v,int32_t s,int32_t t,uint32_t *out)
{
    if(!v||!out||!v->width||!v->height||v->bytes>sizeof(v->data)||v->palette_bytes>sizeof(v->palette)||
       (v->format!=0&&v->format!=2))return -1;
    int x=coord(s,v->width,v->origin_s,(v->tile_arg>>8)&3U,(v->tile_arg>>4)&15U,v->tile_arg&15U);
    int y=coord(t,v->height,v->origin_t,(v->tile_arg>>18)&3U,(v->tile_arg>>14)&15U,(v->tile_arg>>10)&15U);
    if(x<0||y<0)return -1;
    return t64v_rdp_texel_index_m665(v,(unsigned)x,(unsigned)y,out);
}
int t64v_rdp_axis_m665(const T64VRdpViewM654 *v,unsigned axis,int32_t q,uint16_t *out)
{
    if(!v||!out||axis>1||!v->width||!v->height||v->width>1024||v->height>1024)return -1;
    int p=axis?coord(q,v->height,v->origin_t,(v->tile_arg>>18)&3U,(v->tile_arg>>14)&15U,(v->tile_arg>>10)&15U):
        coord(q,v->width,v->origin_s,(v->tile_arg>>8)&3U,(v->tile_arg>>4)&15U,v->tile_arg&15U);
    if(p<0)return -1;
    *out=(uint16_t)p;return 0;
}
int t64v_rdp_texel_index_m665(const T64VRdpViewM654 *v,unsigned x,unsigned y,uint32_t *out)
{
    if(!v||!out||x>=v->width||y>=v->height||v->bytes>sizeof(v->data)||v->palette_bytes>sizeof(v->palette)||
       (v->format!=0&&v->format!=2))return -1;
    uint64_t off=(uint64_t)(unsigned)y*v->stride+(unsigned)x*(v->format==0?2U:1U);
    const uint8_t *texel;
    if(v->format==0){
        if(off+2>v->bytes)return -1;
        texel=v->data+off;
    }else{
        if(off>=v->bytes)return -1;
        unsigned k=2U*v->data[off];if(k+2>v->palette_bytes)return -1;
        texel=v->palette+k;
    }
    *out=t64v_rdp_decode_rgba16_m750(texel);
    return 0;
}
