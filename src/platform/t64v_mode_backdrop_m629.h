#ifndef T64V_MODE_BACKDROP_M629_H
#define T64V_MODE_BACKDROP_M629_H
#include "t64v_cold_graphics_m623.h"
#include "t64v_boot_menu_m602.h"
/* Authenticated Context B backdrop 0 and source rectangle texture/color.
 * CPU presentation approximation: RGBA5551 point samples, alpha-bit
 * cutout, source-over rectangle. Not full N64 RDP rasterization. */
typedef struct {
    uint8_t indexed[77312];
    uint32_t rectangle_rgba;
    uint16_t x0,y0,x1,y1;
    unsigned ready;
} T64VModeBackdropM629;
int t64v_mode_backdrop_assets_m629(T64VRom *,const T64VColdGraphicsM623 *,T64VModeBackdropM629 *);
int t64v_mode_backdrop_overlay_m629(const T64VModeBackdropM629 *,uint32_t *,size_t);
int t64v_mode_surface_m629(const T64VModeBackdropM629 *,const T64VSessionMenuAssetsM566 *,const T64VBootWorkerM580 *,const T64VBootServiceM596 *,uint32_t *,uint32_t *,size_t);
#endif
