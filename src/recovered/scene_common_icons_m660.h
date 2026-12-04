#ifndef T64V_SCENE_COMMON_ICONS_M660_H
#define T64V_SCENE_COMMON_ICONS_M660_H
#include <stdint.h>
#include <stddef.h>
typedef struct {
    uint32_t words[64],word_count,next_cursor,visible;
} T64VCommonIconsM660;
/* Source 24AD4..24C58. Four 64-byte records, paired icon lists
 * 800DF5E4/800DF5E8 and original copy-cycle rectangles. */
int t64v_common_icons_m660(const uint8_t *,size_t,const uint32_t [2],uint32_t,T64VCommonIconsM660 *);
#endif
