#ifndef T64V_VITA_BOOT_MENU_M602_H
#define T64V_VITA_BOOT_MENU_M602_H
#include "t64v_vita_boot_image_m597.h"
#include "../platform/t64v_boot_menu_m602.h"
/* Reuse the existing M597 owned texture. Compose/upload before begin;
 * then existing M597 draw after clear. Unsupported phase returns 1
 * and hides old texture, so no stale menu is rendered. */
int t64v_vita_boot_menu_prepare_m602(T64VVitaBootImageM597 *,
    const T64VSessionMenuAssetsM566 *,const T64VBootWorkerM580 *,
    const T64VBootServiceM596 *,uint32_t *,uint32_t *,size_t);
#endif
