#ifndef T64V_SCENE_RDP_PACKETS_M651_H
#define T64V_SCENE_RDP_PACKETS_M651_H
#include <stdint.h>
#include <stddef.h>
/* Source command state captured before each rectangle. Keep the exact
 * register words; texture transfer and RDP pixel blending are separate. */
typedef struct {
    uint32_t image_op,image_address,tile_op,tile_arg,load_op,load_arg;
} T64VRdpLoadM651;
typedef struct {
    uint32_t command_index,rectangle[6],tile_op,tile_arg,size_op,size_arg;
    uint32_t mode_high,mode_low,combine_op,combine_arg,primitive_rgba;
    T64VRdpLoadM651 texture,palette;
} T64VRdpRectM651;
typedef struct {uint32_t rectangles,block_loads,tile_loads,palette_loads;} T64VRdpReportM651;
/* Interpret flattened gameplay list register changes; refuse unknown
 * drawing/control commands or malformed rectangles. No GPU or pixel calls.
 * Caller buffer capacity measured in rectangle records. */
int t64v_rdp_packets_m651(const uint32_t *,size_t,T64VRdpRectM651 *,size_t,T64VRdpReportM651 *);
/* Disposable records may be partially written on failure; report is atomic. */
int t64v_rdp_packets_scratch_m666(const uint32_t *,size_t,T64VRdpRectM651 *,size_t,T64VRdpReportM651 *);
#endif
