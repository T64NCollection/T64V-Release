#ifndef T64V_SCENE_RDP_VIEW_M654_H
#define T64V_SCENE_RDP_VIEW_M654_H
#include "scene_rdp_transfer_m652.h"
/* Bounded linear texture view of original load bytes. Source RGBA16
 * and CI8, RGBA16 TLUT only. No hardware TMEM/filtering/blender claims. */
typedef struct {
    uint8_t data[4096],palette[512];
    uint32_t bytes,palette_bytes,width,height,stride,format;
    uint32_t tile_arg,origin_s,origin_t;
} T64VRdpViewM654;
int t64v_rdp_view_m654(const T64VRdpRectM651 *,int (*)(void *,uint32_t,void *,size_t),void *,T64VRdpViewM654 *);
int t64v_rdp_texel_m654(const T64VRdpViewM654 *,int32_t,int32_t,uint32_t *);
/* M665: separate axis mapping from texel lookup. Lets the renderer
 * calculate each visible row/column coordinate once per rectangle. */
int t64v_rdp_axis_m665(const T64VRdpViewM654 *,unsigned,int32_t,uint16_t *);
int t64v_rdp_texel_index_m665(const T64VRdpViewM654 *,unsigned,unsigned,uint32_t *);
/* Expand one big-endian RGBA5551 texel to the renderer's ABGR word. */
static inline uint32_t t64v_rdp_decode_rgba16_m750(const uint8_t texel[2])
{
    unsigned word=((unsigned)texel[0]<<8)|texel[1];
    uint32_t rgb=((word>>8)&0xf8U)|((word<<5)&0xf800U)|((word<<18)&0xf80000U);
    return rgb|((rgb>>5)&0x070707U)|((word&1U)?0xff000000U:0);
}
#ifdef T64V_STAGED_VIEW_M907
/* Private invalid view only: output may change on failure; on success
 * only data[0:bytes], palette[0:palette_bytes], and metadata are defined.
 * Never expose this as the public transactional view or read its tails. */
int t64v_rdp_view_staged_m907(const T64VRdpRectM651 *,
    int (*)(void *,uint32_t,void *,size_t),void *,T64VRdpViewM654 *);
#endif
#endif
