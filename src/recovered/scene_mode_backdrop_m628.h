#ifndef T64V_SCENE_MODE_BACKDROP_M628_H
#define T64V_SCENE_MODE_BACKDROP_M628_H
#include <stdint.h>
#include <stddef.h>
typedef struct {
    uint32_t words[10]; /* five original GBI pairs */
    uint32_t next_cursor;
} T64VModeBackdropM628;
/* Original phase4 foreground prefix 235CC..23648. Exact command words,
 * caller supplies the original resident backdrop list pointer. */
int t64v_mode_backdrop_m628(const uint8_t *,size_t,uint32_t,uint32_t,T64VModeBackdropM628 *);
#endif
