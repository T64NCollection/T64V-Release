#ifndef T64V_BOARD_START_RESOURCE_M483_H
#define T64V_BOARD_START_RESOURCE_M483_H
#include "t64v_board_start_producer_m482.h"
/* Live audio state for the original old-resource transition 80025834.
 * The object pointer, 52-byte object prefix and 14 supported signed
 * table entries are caller-owned RAM, not fabricated ROM defaults.
 * No playback, asynchronous audio scheduling or new resource load. */
typedef struct {
    uint32_t phase;          /* 800482E4 */
    uint32_t selected_index; /* 800482D8 */
    uint32_t object_address; /* 8013FD80 */
    uint8_t object[52];      /* +2C word, +32 signed halfword */
    int16_t table[14];       /* live 8004B9CC..8004B9E7 */
    int16_t resource;        /* 8013FD9C */
    int16_t value;           /* 800482CC */
    int16_t countdown;       /* 800482D0 */
} T64VBoardStartResourceM483;
typedef struct {
    uint32_t stop_pc,branch,return_v0;
} T64VBoardStartResourceReportM483;
/* Genuine setup6/8/10 -> gameplay5/7/9 old-resource path only.
 * On success both entry and M481 event stop advance to 800203D4;
 * mapping values remain unchanged. Branch1 phase!=1, 2 object word
 * zero, 3 actual transition. No new-resource 800258D0 call. */
int t64v_original_board_start_resource_m483(
    const T64VOriginalSetupStateM468 *setup,T64VOriginalUpdateHandlerEntry *entry,
    T64VBoardStartEventsM481 *events,T64VBoardStartResourceM483 *audio,
    T64VBoardStartResourceReportM483 *out);
#endif
