#ifndef T64V_COLD_SESSION_M613_H
#define T64V_COLD_SESSION_M613_H
#include "t64v_boot_live_m611.h"
#include "t64v_session_save_m550.h"
#include "../../romloader/t64v_boot_owner_m584.h"
enum { T64V_COLD_MENU_M613=1,T64V_COLD_PUBLISHED_M613=2,T64V_COLD_LIVE_M613=3,T64V_COLD_RETURNED_TITLE_M712=4 };
enum { T64V_COLD_SCORE_LOAD_FAILED = -200 };
/* Native virtual allocation plan, not original heap recovery. Context
 * A/B/C and initial RNG/descriptor state remain explicitly supplied.
 * Audio is silent with a caller-selected guest queue allocation. */
typedef struct {
    T64VBootPlanM581 boot;
    uint32_t copy_base,command_base,resource_payload,worker_sp;
    uint32_t prepare_control,audio_object,audio_nodes,audio_count,scratch_guest;
    T64VBoardCreateLayoutM474 layout;
} T64VColdPlanM613;
typedef struct {
    uint32_t state,worker_sp,scratch_guest,arena_cursor;
    T64VBootRuntimeM581 boot;
    T64VBootExchangeM585 exchange;
    T64VBootModePaletteM601 palette;
    T64VBootServiceM596 service;
    T64VSessionInputClockM549 clock;
    T64VMultiFrameM505 frame;
    T64VBoardStartProducerM482 producer;
    T64VBoardCreateLayoutM474 layout;
    T64VRoundAudioM510 audio;
    T64VHighscoreSaveM524 save;
    uint8_t arena[0x700];
} T64VColdSessionM613;
typedef struct {
    uint32_t before,after;
    T64VBootWorkerReportM580 menu;
    T64VBootLiveReportM611 live;
} T64VColdReportM613;
/* Heap/static allocation recommended. Optional existing save directory:
 * Missing files use ROM defaults. Unreadable score data returns
 * T64V_COLD_SCORE_LOAD_FAILED without writing score files.
 * Context callback side effects and ROM read counters are not rolled back. */
int t64v_cold_init_m613(T64VRom *,const T64VColdPlanM613 *,const char *,
    T64VOriginalInitHook,void *,T64VColdSessionM613 *);
/* One original modeled worker boundary. At first published board the
 * first render delivery is required before next dispatch (return 1
 * unchanged if not delivered). No automatic delivery or OS timing.
 * The owner contains no borrowed pointers after init. */
int t64v_cold_tick_m613(T64VRom *,T64VColdSessionM613 *,const T64VRawPad [4],
    const T64VBootDeliveryM596 *,T64VColdReportM613 *);
int t64v_cold_tick_workspace_m673(T64VRom *,T64VColdSessionM613 *,const T64VRawPad [4],
    const T64VBootDeliveryM596 *,T64VColdReportM613 *,T64VLiveWorkspaceM673 *);
int t64v_cold_tick_workspaces_m675(T64VRom *,T64VColdSessionM613 *,const T64VRawPad [4],
    const T64VBootDeliveryM596 *,T64VColdReportM613 *,T64VLiveWorkspaceM673 *,T64VMenuWorkspaceM675 *);
#endif
