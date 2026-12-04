#ifndef T64V_TITLE_SURFACE_M627_H
#define T64V_TITLE_SURFACE_M627_H
#include "t64v_boot_menu_m602.h"
typedef struct {uint8_t text[64];uint32_t length,flags,rgba;int16_t x,y;unsigned ready;} T64VTitleAssetsM627;
int t64v_title_assets_m627(T64VRom *,const T64VSessionMenuAssetsM566 *,T64VTitleAssetsM627 *);
int t64v_title_surface_m627(const T64VTitleAssetsM627 *,const T64VSessionMenuAssetsM566 *,const T64VBootWorkerM580 *,const T64VBootServiceM596 *,uint32_t *,uint32_t *,size_t);
#endif
