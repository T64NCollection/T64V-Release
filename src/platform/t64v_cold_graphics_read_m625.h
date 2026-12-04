#ifndef T64V_COLD_GRAPHICS_READ_M625_H
#define T64V_COLD_GRAPHICS_READ_M625_H
#include "t64v_cold_graphics_m623.h"
/* Bounded read-only mapping of recovered resident graphics bytes and
 * source global pointer tables. No fake allocation headers, released
 * textures, mutable worker RAM, or unknown globals. Each request must
 * fit a single published region. On error destination unchanged. */
int t64v_cold_graphics_read_m625(const T64VColdGraphicsM623 *,uint32_t,void *,size_t);
/* Compatible with existing original runtime display-list resolver. */
int t64v_cold_graphics_read32_m625(void *,uint32_t,uint32_t *);
/* Immutable resident layout index. Owner must remain at the same address
 * and its resident allocation layout must not change during index lifetime.
 * Data bytes themselves are read from the owner, not cached copies. */
#define T64V_GRAPHICS_INDEX_CAP_M668 320U
typedef struct {uint32_t base,size,offset,kind;} T64VColdGraphicsRegionM668;
typedef struct {
    T64VColdGraphicsRegionM668 entries[T64V_GRAPHICS_INDEX_CAP_M668];
    uint32_t count;
    const T64VColdGraphicsM623 *owner;
} T64VColdGraphicsIndexM668;
int t64v_cold_graphics_index_m668(const T64VColdGraphicsM623 *,T64VColdGraphicsIndexM668 *);
int t64v_cold_graphics_read_indexed_m668(const T64VColdGraphicsIndexM668 *,uint32_t,void *,size_t);
#endif
