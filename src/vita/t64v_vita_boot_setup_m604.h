#ifndef T64V_VITA_BOOT_SETUP_M604_H
#define T64V_VITA_BOOT_SETUP_M604_H
#include "t64v_vita_boot_image_m597.h"
#include "../platform/t64v_boot_setup_menu_m604.h"
/* Owns no new texture. Caller prepares before begin and draws via M597
 * after clear. Stage0..3 on the source-selected background. */
int t64v_vita_boot_setup_prepare_m604(T64VVitaBootImageM597 *,
    const T64VSessionMenuAssetsM566 *,const T64VSetupMenuAssetsM571 *,
    const T64VReadyAssetsM577 *,const T64VBootWorkerM580 *,
    const T64VBootServiceM596 *,uint32_t *,uint32_t *,size_t);
#endif
