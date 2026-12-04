#ifndef T64V_BOOT_MODE_M601_INTERNAL_H
#define T64V_BOOT_MODE_M601_INTERNAL_H
#include "t64v_boot_mode_m601.h"
#include "t64v_boot_setup_m603.h"
#include "../../romloader/t64v_outer_setup_m513.h"
typedef int (*T64VColdSetupBodyM603)(T64VRom *,T64VOriginalSetupStateM468 *,
    uint32_t,uint32_t,T64VOuterSetupM513 *);
int t64v_boot_mode_tick_internal_m603(T64VRom *,T64VBootExchangeM585 *,
    T64VOriginalSceneNodeGraphInit *,T64VBootWorkerM580 *,
    T64VSessionInputClockM549 *,const T64VRawPad[4],uint32_t,
    T64VBootServiceM596 *,const T64VBootDeliveryM596 *,T64VBootModePaletteM601 *,
    T64VBootWorkerHookM580,void *,T64VBootWorkerReportM580 *,T64VColdSetupBodyM603);
int t64v_boot_mode_workspace_internal_m675(T64VRom *,T64VBootExchangeM585 *,T64VOriginalSceneNodeGraphInit *,
    T64VBootWorkerM580 *,T64VSessionInputClockM549 *,const T64VRawPad[4],uint32_t,
    T64VBootServiceM596 *,const T64VBootDeliveryM596 *,T64VBootModePaletteM601 *,
    T64VBootWorkerHookM580,void *,T64VBootWorkerReportM580 *,T64VMenuWorkspaceM675 *,T64VColdSetupBodyM603);
/* Only for an isolated staged cold-construction transaction. The public
 * menu/owner APIs retain the M727 all-ready refusal. */
int t64v_boot_join_transition_m733(T64VRom *,T64VBootExchangeM585 *,
    T64VOriginalSceneNodeGraphInit *,T64VBootWorkerM580 *,
    T64VSessionInputClockM549 *,const T64VRawPad[4],uint32_t,
    T64VBootServiceM596 *,const T64VBootDeliveryM596 *,T64VBootModePaletteM601 *,
    T64VBootWorkerReportM580 *);
#endif
