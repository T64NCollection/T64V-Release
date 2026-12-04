#ifndef T64V_GPU_PLAY_RECTS_H
#define T64V_GPU_PLAY_RECTS_H
#include "../play_slice/t64v_play_slice.h"
#include <stddef.h>
#include <stdint.h>
/* M373 source-backed original ROM board/piece → GPU drawing commands.
 * Layout/color/line animations are the EXISTING M331 DEV approximation,
 * not the original Nintendo N64 RDP renderer. No game state mutation.
 * Each cell has <=3 blocks, and 25 5x5 piece bytes can expand <=4x.
 * Upper bound is 200*3 + 25*4*3 = 900 commands for 10x20 board.
 */
#define T64V_GPU_PLAY_RECT_CAP 900U
#define T64V_GPU_PLAY_X 298
#define T64V_GPU_PLAY_Y 70
#define T64V_GPU_PLAY_CELL 21
#define T64V_GPU_PLAY_W (10*T64V_GPU_PLAY_CELL)
#define T64V_GPU_PLAY_H (20*T64V_GPU_PLAY_CELL)
typedef struct {
    int16_t x,y,w,h;
    uint32_t color;
} T64VGpuPlayRect;
typedef struct {
    size_t count;
    T64VGpuPlayRect rects[T64V_GPU_PLAY_RECT_CAP];
} T64VGpuPlayRects;
/* Emits the complete mutable board interior; caller draws one dark
 * background rectangle + border, then these in order through Vita GXM.
 * The source user-ROM active 5x5 pattern is cached by original slice.
 * Invalid input leaves output count/pixels untouched.
 */
int t64v_gpu_play_rects_build(T64VPlaySlice *slice,T64VGpuPlayRects *out);
#endif
