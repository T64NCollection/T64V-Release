#ifndef T64V_SCENE_RDP_TRANSFER_M652_H
#define T64V_SCENE_RDP_TRANSFER_M652_H
#include "scene_rdp_packets_m651.h"
typedef struct {
    uint32_t address,bytes,requested_bytes,row_bytes,rows,source_stride;
    uint32_t format,size,kind;
} T64VRdpTransferM652;
/* Read the actual source bytes selected by a load packet. Block and tile
 * reads must be complete. A TLUT may have fewer resident entries than
 * the requested 256; publish only the verified available prefix.
 * This is a linear source-byte view, not an emulation of TMEM swizzling. */
int t64v_rdp_transfer_m652(const T64VRdpLoadM651 *,
    int (*)(void *,uint32_t,void *,size_t),void *,
    uint8_t *,size_t,T64VRdpTransferM652 *);
#ifdef T64V_STAGED_VIEW_M907
/* Private texture storage may be partially changed on reader failure.
 * Report remains transactional; only report.bytes are usable on success. */
int t64v_rdp_transfer_staged_m907(const T64VRdpLoadM651 *,
    int (*)(void *,uint32_t,void *,size_t),void *,uint8_t *,size_t,T64VRdpTransferM652 *);
#endif
#endif
