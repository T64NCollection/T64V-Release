#ifndef T64V_SCENE_RECT_CLIP_M633_H
#define T64V_SCENE_RECT_CLIP_M633_H
#include "scene_game_draw_m630.h"
typedef struct {int16_t left,top,right,bottom;} T64VClipRectM633;
/* Original 188BC..18A10: clipped textured rectangle, including original
 * edge bias (0 for copy-size, 1 for regular-size) and texture origin.
 * Return 1 for rejected rectangle, with unchanged cursor and zero words. */
int t64v_rect_clip_m633(uint32_t,int16_t,int16_t,int16_t,int16_t,int32_t,int32_t,const T64VClipRectM633 *,unsigned,T64VRectPacketM630 *);
#endif
