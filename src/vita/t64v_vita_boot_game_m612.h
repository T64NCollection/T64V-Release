#ifndef T64V_VITA_BOOT_GAME_M612_H
#define T64V_VITA_BOOT_GAME_M612_H
#include "t64v_vita_boot_image_m597.h"
#include "../platform/t64v_session_rects_m557.h"
#include "../../romloader/t64v_multi_frame_m505.h"
/* Developer gameplay presentation: original source-selected image under
 * the bounded M557 board/preview rectangles. No simulation, scheduler,
 * original RDP board geometry or physical Vita timing is implied.
 * Caller owns texture and rectangle scratch; prepare before begin,
 * draw after clear. Failed non-alias prepare hides previous draw;
 * invalid alias calls are rejected before mutating owner state. */
typedef struct {
    T64VVitaBootImageM597 image;
    unsigned visible;
    const T64VSessionRectsM557 *prepared;
} T64VVitaBootGameM612;
int t64v_vita_boot_game_init_m612(T64VVitaBootGameM612 *);
int t64v_vita_boot_game_prepare_m612(T64VVitaBootGameM612 *,T64VRom *,
    const T64VMultiFrameM505 *,const T64VBootServiceM596 *,int,int,int,
    T64VSessionRectsM557 *);
int t64v_vita_boot_game_draw_m612(const T64VVitaBootGameM612 *);
void t64v_vita_boot_game_close_m612(T64VVitaBootGameM612 *);
#endif
