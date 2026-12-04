#ifndef T64V_MULTI_WINNER_M506_H
#define T64V_MULTI_WINNER_M506_H
#include "t64v_multi_frame_m505.h"
#include "t64v_board_start_resource_m483.h"
typedef struct {
    uint32_t stop_pc,survivors,first_three_wins,resource_branch;
} T64VMultiWinnerM506;
typedef struct {
    T64VMultiFrameReportM505 frame;
    T64VMultiWinnerM506 winner;
} T64VMultiEndReportM506;
/* Real winner boundary -> 15580, including live old-resource request. */
int t64v_original_multi_winner_m506(T64VOriginalSetupStateM468 *setup,
    T64VOriginalUpdateHandlerEntry *entry,T64VBoardCreateSlotM472 *slot,
    const T64VMultiInteractionM504 *interaction,T64VBoardStartResourceM483 *resource,
    T64VMultiWinnerM506 *out);
int t64v_rom_multi_winner_return_m506(T64VRom *rom,T64VOriginalSetupStateM468 *setup,
    T64VOriginalUpdateHandlerEntry *entry,const T64VBoardCreateSlotM472 *slot,
    const T64VMultiWinnerM506 *winner,T64VBoardCreateFinishM479 *finish);
/* Atomic final active update, producer, following selector4 dispatch.
 * Resource RAM remains caller-owned and is staged with the whole frame.
 * The selector4 body itself is not executed. */
int t64v_rom_multi_end_frame_m506(T64VRom *rom,const T64VBoardCreateLayoutM474 *layout,
    const T64VMultiStackM505 *stack,const uint8_t pads[64],T64VMultiFrameM505 *frame,
    T64VBoardStartResourceM483 *resource,T64VMultiEndReportM506 *out);
#endif
