#ifndef T64V_JOIN_MENU_M730_H
#define T64V_JOIN_MENU_M730_H
#include "t64v_setup_menu_m571.h"
#include "t64v_boot_menu_m602.h"
#include "../recovered/scene_join_render_m729.h"
#define T64V_JOIN_LEVELS_M730 31U
#define T64V_JOIN_HEIGHTS_M730 6U
#define T64V_JOIN_STRINGS_M730 8U
typedef struct {
    uint32_t table[2];
    T64VSetupLabelM571 levels[T64V_JOIN_LEVELS_M730];
    T64VSetupLabelM571 heights[T64V_JOIN_HEIGHTS_M730];
} T64VJoinValuesM730;
typedef struct {
    uint32_t address;
    size_t length;
    uint8_t text[T64V_TEXT_PREVIEW_LABEL_CAPACITY];
} T64VJoinStringM730;
typedef struct {
    /* Regular heading, four physical-slot label lists, then Bio heading. */
    T64VSetupLabelListM571 lists[6];
    T64VJoinValuesM730 values[4];
    T64VJoinStringM730 strings[T64V_JOIN_STRINGS_M730];
    unsigned ready;
} T64VJoinMenuAssetsM730;
/* Owner-ROM only, heap-staged and atomic. No original strings or graphics
 * in source. Existing M571 assets and their ABI are unchanged. */
int t64v_join_menu_assets_m730(T64VRom *,T64VJoinMenuAssetsM730 *);
/* Uncached ordered overlay on an initialized 320x240 scratch image.
 * Developer source-over compositor; scratch may be partial on failure. */
int t64v_join_overlay_m730(const T64VSetupMenuAssetsM571 *,
    const T64VSessionMenuAssetsM566 *,const T64VJoinMenuAssetsM730 *,
    const T64VJoinRenderRequestM729 *,uint32_t *,size_t);
/* Regular or Bio stage1 with the multiplayer choice selected. Pixels are
 * committed only after background conversion and every overlay succeeds. */
int t64v_boot_join_surface_m730(const T64VSessionMenuAssetsM566 *,
    const T64VSetupMenuAssetsM571 *,const T64VJoinMenuAssetsM730 *,
    const T64VBootWorkerM580 *,const T64VBootServiceM596 *,
    uint32_t *,uint32_t *,size_t);
#endif
