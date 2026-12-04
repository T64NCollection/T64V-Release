#ifndef T64V_SESSION_VIEW_M552_H
#define T64V_SESSION_VIEW_M552_H
#include "../../romloader/t64v_multi_frame_m505.h"
/* Read-only presentation data from recovered session RAM. No inferred
 * original screen clipping, palette, blink interpretation, or RDP timing.
 * All 32 source rows and raw tags are retained. Piece pattern comes
 * exclusively from the authenticated owner ROM. */
typedef struct {
    int16_t group,variant,size_flag,selector,display_selector,x,y,extra;
    uint8_t shape[25];
} T64VSessionPieceM552;
typedef struct {
    int16_t owner,category,mode,width,height,state,level,lines,paused;
    uint32_t score,record;
    T64VSessionPieceM552 active,preview;
    uint8_t grid[640],motion[640],marked[32];
    uint32_t blink[32];
} T64VSessionViewM552;
/* Board snapshots only, for initialized single-player active/result
 * scenes. No mutation of game state; ROM read statistics may advance. */
int t64v_session_view_m552(T64VRom *rom,const T64VMultiFrameM505 *frame,
    T64VSessionViewM552 *out);
#endif
