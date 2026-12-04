#ifndef T64V_OLD_RESOURCE_INTERNAL_H
#define T64V_OLD_RESOURCE_INTERNAL_H
#include "t64v_board_start_resource_m483.h"
/* Staged live audio, exact 25834 leaf. Caller owns validation and rollback. */
int t64v_original_old_resource_internal(T64VBoardStartResourceM483 *audio,
    T64VBoardStartResourceReportM483 *r);
#endif
