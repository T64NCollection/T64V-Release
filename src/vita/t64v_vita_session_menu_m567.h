#ifndef T64V_VITA_SESSION_MENU_M567_H
#define T64V_VITA_SESSION_MENU_M567_H
#include "../platform/t64v_session_menu_m566.h"
#include "../platform/t64v_setup_menu_m571.h"
#include "../platform/t64v_ready_menu_m577.h"
#include "t64v_vita_session_frame_m560.h"
#include <vita2d.h>
/* Caller owns GPU initialization and the two 320x240 CPU surfaces.
 * Texture ownership is explicit; free only after GPU sampling ends. */
typedef struct {
    const T64VSessionMenuAssetsM566 *assets;
    uint32_t *scratch,*pixels;
    size_t capacity;
    vita2d_texture *texture;
    T64VSessionMenuSurfaceM566 cache;
    uint32_t background;
    unsigned visible,uploaded;
    const T64VSetupMenuAssetsM571 *setup_assets;
    T64VSetupMenuCacheM571 setup_cache;
    T64VSettingsMenuCacheM575 settings_cache;
    const T64VReadyAssetsM577 *ready_assets;
    T64VReadyCacheM577 ready_cache;
    unsigned family; /* 0 none, 1 main mode, 2 setup labels, 3 settings, 4 ready */
} T64VVitaSessionMenuM567;
/* Caller supplies a zero-initialized object; no ROM loads here. */
int t64v_vita_session_menu_init_m567(T64VVitaSessionMenuM567 *,
    const T64VSessionMenuAssetsM566 *,uint32_t *,uint32_t *,size_t,uint32_t);
/* Optional cached stage0/1/2 label source; NULL detaches it. */
int t64v_vita_session_menu_setup_m572(T64VVitaSessionMenuM567 *,const T64VSetupMenuAssetsM571 *);
int t64v_vita_session_menu_ready_m578(T64VVitaSessionMenuM567 *,const T64VReadyAssetsM577 *);
void t64v_vita_session_menu_close_m567(T64VVitaSessionMenuM567 *);
/* Before begin_drawing, then after clear_screen respectively. */
int t64v_vita_session_menu_prepare_m567(void *,const T64VMultiFrameM505 *);
int t64v_vita_session_menu_draw_m567(void *);
T64VSessionPresenterM568 t64v_vita_session_menu_presenter_m568(T64VVitaSessionMenuM567 *);
#endif
