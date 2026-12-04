#ifndef T64V_BOOT_SETUP_MENU_M604_H
#define T64V_BOOT_SETUP_MENU_M604_H
#include "t64v_boot_menu_m602.h"
#include "t64v_setup_menu_m571.h"
#include "t64v_ready_menu_m577.h"
/* Composites phase6/8/10 decoded stage0..3 on live source image.
 * Single-player only after stage0. No cache: background may change
 * independently of the scene. Scratch can change on failure. */
int t64v_boot_setup_surface_m604(const T64VSessionMenuAssetsM566 *,
    const T64VSetupMenuAssetsM571 *,const T64VReadyAssetsM577 *,
    const T64VBootWorkerM580 *,const T64VBootServiceM596 *,
    uint32_t *,uint32_t *,size_t);
#endif
