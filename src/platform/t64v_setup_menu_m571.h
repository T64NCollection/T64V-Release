#ifndef T64V_SETUP_MENU_M571_H
#define T64V_SETUP_MENU_M571_H
#include "t64v_session_menu_m566.h"
#include "../recovered/scene_setup_render_request_m570.h"
#include "../recovered/scene_settings_render_m574.h"
#define T64V_SETUP_LISTS_M571 12U
#define T64V_SETTING_VALUE_COUNT_M575 44U
#define T64V_SETUP_LABELS_M571 4U
typedef struct {
    uint8_t text[T64V_TEXT_PREVIEW_LABEL_CAPACITY];
    size_t length;
    int16_t x,y,flag12,flag14;
    uint8_t spacing,alignment,fixed_width;
} T64VSetupLabelM571;
typedef struct {
    uint32_t table,count;
    T64VSetupLabelM571 labels[T64V_SETUP_LABELS_M571];
} T64VSetupLabelListM571;
typedef struct {
    T64VSetupLabelListM571 lists[T64V_SETUP_LISTS_M571];
    T64VSetupLabelM571 values[T64V_SETTING_VALUE_COUNT_M575];
    unsigned ready;
} T64VSetupMenuAssetsM571;
typedef struct {
    T64VSetupRenderRequestM570 request;
    uint32_t background;
    unsigned ready;
} T64VSetupMenuCacheM571;
/* Load only authenticated original records and label bytes. No graphics
 * blobs packaged. Cache must be reset when assets or pixels change. */
int t64v_setup_menu_assets_m571(T64VRom *,T64VSetupMenuAssetsM571 *);
int t64v_setup_menu_surface_m571(const T64VSetupMenuAssetsM571 *,
    const T64VSessionMenuAssetsM566 *,const T64VSetupRenderRequestM570 *,
    uint32_t,uint32_t *,uint32_t *,size_t,T64VSetupMenuCacheM571 *);
typedef struct {
    T64VSettingsRenderM574 request;
    uint32_t background;
    unsigned ready;
} T64VSettingsMenuCacheM575;
int t64v_settings_menu_surface_m575(const T64VSetupMenuAssetsM571 *,
    const T64VSessionMenuAssetsM566 *,const T64VSettingsRenderM574 *,
    uint32_t,uint32_t *,uint32_t *,size_t,T64VSettingsMenuCacheM575 *);
/* Draw on an already initialized caller scratch image. No cache;
 * scratch may be partial on invalid assets, never published here. */
int t64v_setup_overlay_m604(const T64VSetupMenuAssetsM571 *,const T64VSessionMenuAssetsM566 *,
    const T64VSetupRenderRequestM570 *,uint32_t *,size_t);
int t64v_settings_overlay_m604(const T64VSetupMenuAssetsM571 *,const T64VSessionMenuAssetsM566 *,
    const T64VSettingsRenderM574 *,uint32_t *,size_t);
/* Shared checked primitives for the additional owner-ROM join families.
 * Loader is atomic; draws touch scratch only. Existing asset ABI is unchanged. */
int t64v_setup_label_load_m730(T64VRom *,const uint8_t [16],T64VSetupLabelM571 *,unsigned);
int t64v_setup_list_draw_m730(const T64VSetupLabelListM571 *,const T64VSessionMenuAssetsM566 *,
    const T64VSetupRenderListM570 *,uint32_t *,size_t);
int t64v_setup_value_draw_m730(const T64VSetupLabelM571 *,const T64VSessionMenuAssetsM566 *,
    unsigned,uint32_t *,size_t);
#endif
