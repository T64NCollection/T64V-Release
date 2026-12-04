#ifndef T64V_SESSION_MENU_M566_H
#define T64V_SESSION_MENU_M566_H
#include "../../romloader/t64v_multi_frame_m505.h"
#include "../../romloader/t64v_original_menu_scene_preview.h"
/* Owner-ROM data loaded once; no original assets in the executable. */
typedef struct {
    T64VTextPreview text;
    T64VAtlasPreview atlas;
    T64VOriginalMenuGeometry geometry;
    T64VOriginalMenuStyle style;
    unsigned ready;
} T64VSessionMenuAssetsM566;
/* Exact renderer input halfwords from the current decoded phase4
 * snapshot. This is not a claim of exact original VI consumer timing. */
typedef struct {
    uint16_t halfword;
    int16_t initializer,parameter;
} T64VSessionMenuKeyM566;
typedef struct {
    T64VSessionMenuKeyM566 key;
    T64VOriginalMenuColors colors;
    uint32_t background;
    unsigned ready;
} T64VSessionMenuSurfaceM566;
int t64v_session_menu_assets_m566(T64VRom *,T64VSessionMenuAssetsM566 *);
/* Convert the resident Context C source tiles instead of decoding the same atlas again. */
int t64v_session_menu_assets_tiles_m624(T64VRom *,const uint8_t [20480],T64VSessionMenuAssetsM566 *);
int t64v_session_menu_key_m566(const T64VMultiFrameM505 *,T64VSessionMenuKeyM566 *);
/* Opaque 320x240 developer preview; exact source label geometry/color
 * inputs, approximate RGB blend. Caller owns two full disjoint buffers.
 * Cache belongs to this assets + published pixel buffer pair; zero on
 * reload/replacement. Returns 0 rebuilt, 1 identical key, -1 invalid. */
int t64v_session_menu_surface_m566(const T64VSessionMenuAssetsM566 *,
    const T64VSessionMenuKeyM566 *,uint32_t background,uint32_t *scratch,
    uint32_t *pixels,size_t count,T64VSessionMenuSurfaceM566 *cache);
#endif
