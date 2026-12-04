#include "t64v_boot_setup_m603.h"
#include "t64v_boot_mode_m601_internal.h"
int t64v_boot_setup_tick_m603(T64VRom *rom,T64VBootExchangeM585 *e,
    T64VOriginalSceneNodeGraphInit *g,T64VBootWorkerM580 *w,
    T64VSessionInputClockM549 *clock,const T64VRawPad raw[4],uint32_t sp,
    T64VBootServiceM596 *s,const T64VBootDeliveryM596 *d,T64VBootModePaletteM601 *palette,
    T64VBootWorkerHookM580 event,void *ctx,T64VBootWorkerReportM580 *out)
{
    return t64v_boot_mode_tick_internal_m603(rom,e,g,w,clock,raw,sp,s,d,palette,event,ctx,out,t64v_rom_cold_setup_body_m603);
}

int t64v_boot_setup_workspace_m675(T64VRom *rom,T64VBootExchangeM585 *e,
    T64VOriginalSceneNodeGraphInit *g,T64VBootWorkerM580 *w,
    T64VSessionInputClockM549 *clock,const T64VRawPad raw[4],uint32_t sp,
    T64VBootServiceM596 *s,const T64VBootDeliveryM596 *d,T64VBootModePaletteM601 *palette,
    T64VBootWorkerHookM580 event,void *ctx,T64VBootWorkerReportM580 *out,T64VMenuWorkspaceM675 *workspace)
{
    return t64v_boot_mode_workspace_internal_m675(rom,e,g,w,clock,raw,sp,s,d,palette,event,ctx,out,workspace,t64v_rom_cold_setup_body_m603);
}
