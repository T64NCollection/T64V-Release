#ifndef T64V_SCENE_GAME_TAIL_M658_H
#define T64V_SCENE_GAME_TAIL_M658_H
#include <stdint.h>
#include <stddef.h>
typedef struct {
    uint32_t words[2],word_count,next_cursor;
    uint32_t function,object,factor,mask;
    int32_t selection;
} T64VGameTailM658;
/* Source 24974..24AD4. Returns the exact list prefix and optional
 * original text/statistics helper request, before the common scene tail. */
int t64v_game_tail_m658(const uint8_t *,size_t,const uint32_t [3],uint32_t,T64VGameTailM658 *);
#endif
