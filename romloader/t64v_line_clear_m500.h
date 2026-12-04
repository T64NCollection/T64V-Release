#ifndef T64V_LINE_CLEAR_M500_H
#define T64V_LINE_CLEAR_M500_H
#include "t64v_board_state_m493.h"
#include "t64v_board_start_events_m481.h"
/* Internal staged state2/3 bodies, including validated special-cell
 * geometry and cascade rescan. Optional live M481 records for the original notification. */
int t64v_rom_line_clear_m500(T64VRom *rom,uint8_t *b,uint8_t scene[360],uint32_t *event,T64VBoardStartAudioM481 *audio);
#endif
