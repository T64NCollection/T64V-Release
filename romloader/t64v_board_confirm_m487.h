#ifndef T64V_BOARD_CONFIRM_M487_H
#define T64V_BOARD_CONFIRM_M487_H
#include "t64v_board_selector2_m486.h"
#include "t64v_board_start_resource_m483.h"
/* No-confirmation reaches common tail; confirmation runs original
 * mode classifier and unity gain request through queue entry 3278C.
 * Queue is NOT executed; its two initialized message halfwords and
 * original guest arguments/frame are reported, not invented results. */
typedef struct {
    uint32_t stop_pc,queue_a0,queue_a1,queue_a2,queue_sp,queue_ra;
    int32_t mode_code;
    int16_t message_type,message_value;
} T64VBoardConfirmM487;
int t64v_original_board_confirm_m487(
    T64VOriginalSetupStateM468 *setup,T64VOriginalUpdateHandlerEntry *entry,
    const T64VBoardSelector2M486 *sweep,T64VBoardStartResourceM483 *audio,
    T64VBoardConfirmM487 *out);
#endif
