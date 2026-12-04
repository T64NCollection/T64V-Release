#ifndef T64V_BOOT_BOARD_M606_H
#define T64V_BOOT_BOARD_M606_H
#include "t64v_boot_entry_m605.h"
#include "../../romloader/t64v_multi_frame_m505.h"
/* Complete original board loop and UPDATE return. Explicit caller RAM
 * for descriptors, arena and saved scores. Stops before dispatcher tail;
 * no resource request is acknowledged or discarded. */
int t64v_boot_board_m606(T64VRom *,const T64VColdEntryM605 *,
    T64VBoardCreateLayoutM474 *,T64VBoardDisplayArenaM475 *,
    const uint8_t *,size_t,uint32_t,T64VMultiFrameM505 *);
#endif
