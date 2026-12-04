#ifndef T64V_VITA_SOURCE_GAME_M657_H
#define T64V_VITA_SOURCE_GAME_M657_H
#include "t64v_vita_cold_loop_m614.h"
#include "../platform/t64v_board_surface_m656.h"
typedef struct {
    uint16_t category,mode;
    uint8_t objects[4*64],palette[256],scores[5*8];
} T64VRankingsRenderKeyM1000;
typedef struct T64VVitaSourceGameM657 {
    T64VBoardAssetsM649 assets;
    T64VBoardSurfaceReportM656 last;
    uint8_t text_scratch[32];
    uint32_t presented;
    T64VGameWorkspaceM667 *workspace;
    const T64VColdGraphicsM623 *rankings_owner;
    T64VRankingsRenderKeyM1000 rankings_key;
} T64VVitaSourceGameM657;
/* Opt-in source board surface for the resident-owner loop. The scheduler
 * and source menu paths remain unchanged; no fallback on rendering error.
 * Caller supplies original text scratch and owns both persistent objects. */
int t64v_vita_source_game_init_m657(T64VRom *,const uint8_t [32],T64VVitaSourceGameM657 *);
int t64v_vita_source_frame_m657(T64VRom *,T64VColdGraphicsM623 *,unsigned,uint64_t,
    T64VVitaColdLoopM614 *,T64VVitaSourceGameM657 *,T64VVitaColdReportM614 *);
/* Persistent workspace variant; caller must close exactly once per
 * successful initialization before reinitializing or destroying state. */
int t64v_vita_source_game_init_m667(T64VRom *,const uint8_t [32],T64VVitaSourceGameM657 *);
void t64v_vita_source_game_close_m667(T64VVitaSourceGameM657 *);
int t64v_vita_source_frame_present_m671(T64VRom *,T64VColdGraphicsM623 *,unsigned,uint64_t,
    T64VVitaColdLoopM614 *,T64VVitaSourceGameM657 *,T64VVitaColdReportM614 *,T64VPresentOverlayM671,void *);
/* Opt-in TV-only presentation entry with the M745 silent owner.
 * Persistent source game workspace required; no developer rectangles.
 * M671 remains the ordinary local-controller entry. */
int t64v_vita_source_frame_tv_present_m746(T64VRom *,T64VColdGraphicsM623 *,unsigned,uint64_t,
    T64VVitaColdLoopM614 *,T64VVitaSourceGameM657 *,T64VVitaColdReportM614 *,T64VPresentOverlayM671,void *);
#endif
