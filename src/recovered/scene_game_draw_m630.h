#ifndef T64V_SCENE_GAME_DRAW_M630_H
#define T64V_SCENE_GAME_DRAW_M630_H
#include <stdint.h>
#include <stddef.h>
typedef struct {uint32_t words[6],next_cursor;} T64VRectPacketM630;
typedef struct {uint32_t function,node,cursor;} T64VGameDrawCallM630;
typedef struct {
    uint32_t prefix[2],prefix_count;
    T64VGameDrawCallM630 calls[8];
    uint32_t next_cursor;
} T64VGameDrawRouteM630;
/* Original 1883C rectangle packet: coordinate truncation and signed
 * step low halves exactly as the original source. */
int t64v_rect_packet_m630(uint32_t,int32_t,int32_t,int32_t,int32_t,int32_t,int32_t,T64VRectPacketM630 *);
/* Original 248E0..24974 dispatch prefix. Controlled callee returns
 * supplied by caller; later rendering remains separate. */
int t64v_game_draw_route_m630(const uint8_t *,size_t,uint32_t,const uint32_t [4],uint32_t,const uint32_t [8],T64VGameDrawRouteM630 *);
#endif
