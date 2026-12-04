#ifndef T64V_BOARD_CREATE_LAYOUT_M474_H
#define T64V_BOARD_CREATE_LAYOUT_M474_H
#include "board_create_progress_m473.h"
#include "controller_inactive_reset.h"
/* Actual original 12BA8..12CF4 including DF60 and optional 129B0.
 * Layout bytes supplied by caller from authenticated ROM at layout_record.
 * All four live controller descriptors are caller-owned, not ROM data.
 * Stops BEFORE original JAL12CF8; no board-grid allocation or rendering. */
typedef struct {
    uint8_t descriptors[4][T64V_ORIGINAL_CONTROLLER_DESC_BYTES];
    uint32_t layout_record;
    uint8_t layout_be4[4];
} T64VBoardCreateLayoutM474;
int t64v_original_board_create_layout_m474(
    const T64VOriginalSetupStateM468 *setup,
    const T64VBoardCreatePrefixM471 *prefix,
    T64VBoardCreateSlotM472 *slot,T64VBoardCreateLayoutM474 *layout);
#endif
