#ifndef T64V_SCENE_COMMON_BORDER_M661_H
#define T64V_SCENE_COMMON_BORDER_M661_H
#include <stdint.h>
#include <stddef.h>
typedef struct {uint32_t words[154],word_count,next_cursor,visible;} T64VCommonBorderM661;
/* Source 24C58..251C4 for gameplay phases only. Four original
 * player border records, lazy pattern setup and prepared palette banks. */
int t64v_common_border_m661(const uint8_t *,size_t,uint32_t,T64VCommonBorderM661 *);
#endif
