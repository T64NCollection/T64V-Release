#ifndef T64V_BOOT_SETUP_M603_H
#define T64V_BOOT_SETUP_M603_H
#include "t64v_boot_mode_m601.h"
/* Actual cold path through setup stages0..3 in phases6/8/10.
 * Ready confirmation produces queued5/7/9, not a fabricated board.
 * Original save-derived settings must be supplied by startup owner.
 * M727 joins are supported; all-ready multiplayer construction remains
 * a bounded rejection in this ordinary menu API. */
int t64v_boot_setup_tick_m603(T64VRom *,T64VBootExchangeM585 *,
    T64VOriginalSceneNodeGraphInit *,T64VBootWorkerM580 *,
    T64VSessionInputClockM549 *,const T64VRawPad[4],uint32_t,
    T64VBootServiceM596 *,const T64VBootDeliveryM596 *,T64VBootModePaletteM601 *,
    T64VBootWorkerHookM580,void *,T64VBootWorkerReportM580 *);
/* Reusable menu transaction; lazy resource-image copying. Public M603
 * remains independently staged. No concurrent use of the workspace. */
typedef struct T64VMenuWorkspaceM675 T64VMenuWorkspaceM675;
typedef struct {uint32_t ticks,image_transactions,image_skips;} T64VMenuWorkspaceReportM675;
T64VMenuWorkspaceM675 *t64v_menu_workspace_create_m675(void);
void t64v_menu_workspace_destroy_m675(T64VMenuWorkspaceM675 *);
/* Last failed operation, kept outside the transactional owner/report. */
typedef struct {unsigned stage;int code;} T64VMenuErrorM688;
T64VMenuErrorM688 t64v_menu_workspace_error_m688(const T64VMenuWorkspaceM675 *);
int t64v_menu_workspace_report_m675(const T64VMenuWorkspaceM675 *,T64VMenuWorkspaceReportM675 *);
int t64v_boot_setup_workspace_m675(T64VRom *,T64VBootExchangeM585 *,T64VOriginalSceneNodeGraphInit *,
    T64VBootWorkerM580 *,T64VSessionInputClockM549 *,const T64VRawPad[4],uint32_t,
    T64VBootServiceM596 *,const T64VBootDeliveryM596 *,T64VBootModePaletteM601 *,
    T64VBootWorkerHookM580,void *,T64VBootWorkerReportM580 *,T64VMenuWorkspaceM675 *);
int t64v_boot_title_resume_m712(T64VRom *rom,T64VBootExchangeM585 *e,
    T64VOriginalSceneNodeGraphInit *g,T64VBootWorkerM580 *w,
    T64VSessionInputClockM549 *clock,const T64VRawPad raw[4],uint32_t sp,
    T64VBootServiceM596 *s,const T64VBootDeliveryM596 *d,T64VBootModePaletteM601 *palette,
    T64VBootWorkerReportM580 *out,T64VMenuWorkspaceM675 *workspace);
#endif
