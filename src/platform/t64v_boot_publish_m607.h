#ifndef T64V_BOOT_PUBLISH_M607_H
#define T64V_BOOT_PUBLISH_M607_H
#include "t64v_boot_board_m606.h"
#include "../../romloader/t64v_board_start_resource_m483.h"
/* Source tail/old audio stop/encode, with disabled audio and engine
 * status zero. Retain the real background request in finish.
 * No next dispatch or render-worker acknowledgement here. */
int t64v_boot_publish_m607(T64VRom *,T64VMultiFrameM505 *,T64VBoardStartProducerM482 *);
#endif
