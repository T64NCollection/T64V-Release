#ifndef T64V_BOOT_MENU_M602_H
#define T64V_BOOT_MENU_M602_H
#include "t64v_session_menu_m566.h"
#include "t64v_boot_service_m596.h"
/* Compose the source-selected BE16 background and source main-menu
 * glyphs (phase4) into an opaque RGBA developer surface. Original
 * label positions/colors, approximate RDP blending/VI. Scratch may
 * change on failure; published pixels remain intact. Returns 1 if
 * no display source or not phase4. No ROM reads or GPU calls. */
int t64v_boot_menu_surface_m602(const T64VSessionMenuAssetsM566 *,
    const T64VBootWorkerM580 *,const T64VBootServiceM596 *,
    uint32_t *scratch,uint32_t *pixels,size_t count);
/* Two byte lookups reconstruct the three RGB555 channels. No image data is
 * retained, so scratch transitions and in-place changes take effect immediately. */
typedef struct { uint32_t high[256], low[256]; } T64VBackgroundColorsM709;
void t64v_background_colors_m709(T64VBackgroundColorsM709 *);
int t64v_boot_background_table_m709(const T64VBootServiceM596 *,uint32_t *,size_t,
    const T64VBackgroundColorsM709 *);
/* Borrow the displayed BE16 image until the next service update. */
const uint8_t *t64v_boot_background_source_m724(const T64VBootServiceM596 *);
int t64v_boot_background_m604(const T64VBootServiceM596 *,uint32_t *,size_t);
#ifdef T64V_BACKDROP_REUSE_M905
/* Experimental, single-owner workspace; retains only a stable opaque
 * backdrop, not foreground drawing. Compare all source bytes, never
 * assume an unchanged guest address implies unchanged pixels. Bypass
 * transition frames. No ROM pointer, handle or owner lifetime needed.
 * An absent optional cache selects the original conversion. */
typedef struct {
    uint32_t pixels[76800];
    uint8_t source[153600];
    uint64_t hits,misses,bypasses;
    unsigned valid;
} T64VBackdropReuseM905;
int t64v_boot_background_cached_m905(const T64VBootServiceM596 *,
    uint32_t *,size_t,T64VBackdropReuseM905 *);
#endif
int t64v_boot_menu_overlay_m629(const T64VSessionMenuAssetsM566 *,const T64VBootWorkerM580 *,uint32_t *,size_t);
#endif
