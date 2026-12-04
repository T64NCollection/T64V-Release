#ifndef T64V_GAME_DRAW_MEMORY_M650_H
#define T64V_GAME_DRAW_MEMORY_M650_H
#include "t64v_cold_graphics_m623.h"
#include "t64v_cold_graphics_read_m625.h"
typedef struct {
    T64VRom *rom;
    const T64VColdGraphicsM623 *owner;
} T64VGameDrawMemoryM650;
/* Bounded resident graphics, committed board lists, authenticated static
 * source ROM. No arbitrary guest RAM and no invented allocation headers. */
int t64v_game_draw_read_m650(void *,uint32_t,void *,size_t);
int t64v_game_draw_read32_m650(void *,uint32_t,uint32_t *);
typedef struct {T64VGameDrawMemoryM650 memory;const T64VColdGraphicsIndexM668 *index;} T64VIndexedGameMemoryM668;
int t64v_game_draw_read_indexed_m668(void *,uint32_t,void *,size_t);
#endif
