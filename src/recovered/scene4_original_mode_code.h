#ifndef T64V_SCENE4_ORIGINAL_MODE_CODE_H
#define T64V_SCENE4_ORIGINAL_MODE_CODE_H
#include <stdint.h>
/* Original owner-ROM source function 0x8001D588..0x8001D648.
 * Reads scene+64 UNSIGNED16 dispatcher field first. Original jump
 * table at 0x8004B0E0 selects source+38 or source+20 halfword branch.
 * In source+38 branch: 0->2,1->1,2->0,3->9,else -1.
 * In source+20 branch: 5/6->12,7/8->11,9/10->10,else -1.
 * This is an ORIGINAL numeric SOURCE CODE classifier, not Vita gameplay
 * mode enum, not source menu cursor or source N64 physics rate.
 * Source field20 is NOT source field24 from M294 mode-choice setters. */
int32_t t64v_original_scene4_mode_code(uint16_t field64,
    int16_t field38,int16_t field20);
#endif
