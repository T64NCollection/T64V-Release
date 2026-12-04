#ifndef T64V_READY_MENU_M577_H
#define T64V_READY_MENU_M577_H
#include "../../romloader/t64v_multi_frame_m505.h"
#include "t64v_session_menu_m566.h"
#define T64V_READY_REGIONS_M577 18U
#define T64V_READY_PIXELS_M577 28032U
typedef struct {uint16_t sx,sy,w,h,x,y,atlas_w;uint32_t offset;} T64VReadyRegionM577;
typedef struct {uint16_t x0,y0,x1,y1;} T64VReadyRectM577;
typedef struct {
    uint32_t pixels[T64V_READY_PIXELS_M577];
    T64VReadyRegionM577 regions[T64V_READY_REGIONS_M577];
    T64VReadyRectM577 dim[5];
    uint32_t dim_rgba;
    unsigned region_count,pixel_count,ready;
} T64VReadyAssetsM577;
typedef struct {unsigned selection,mask;} T64VReadyKeyM577;
typedef struct {T64VReadyKeyM577 key;uint32_t background;unsigned ready;} T64VReadyCacheM577;
/* Exact source mask; last two selections share the same highlight. */
int t64v_ready_key_m577(const uint8_t *,size_t,T64VReadyKeyM577 *);
/* Source descriptor tables + six authenticated ROM compressed atlases.
 * Caller owns output, temporary decoder allocation is released. */
int t64v_ready_assets_m577(T64VRom *,T64VReadyAssetsM577 *);
/* Developer opaque RGB approximation of original atlas draw and overlays. */
int t64v_ready_surface_m577(const T64VReadyAssetsM577 *,const T64VReadyKeyM577 *,
    uint32_t,uint32_t *,uint32_t *,size_t,T64VReadyCacheM577 *);
int t64v_ready_overlay_m604(const T64VReadyAssetsM577 *,const T64VReadyKeyM577 *,uint32_t *,size_t);
#endif
