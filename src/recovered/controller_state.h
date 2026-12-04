#ifndef T64V_CONTROLLER_STATE_H
#define T64V_CONTROLLER_STATE_H
#include <stdint.h>
/* Native C behavioral reconstruction of owner-ROM function 0x8000E298.
 * Preserve 4 original slots. Not a Sony Vita input adapter.
 */
enum { T64V_NUM_PADS=4 };
typedef struct {
    uint16_t button;
    int8_t stick_x;
    int8_t stick_y;
    uint8_t error;
    uint8_t unused;
} T64VRawPad;
typedef struct {
    uint16_t connected;   /* offset 0; 0 or 1 */
    uint8_t unused_2;     /* offset 2; cleared only if disconnected */
    uint8_t unused_3;
    uint16_t buttons;     /* offset 4 */
    uint16_t just_pressed;/* offset 6; rising edges */
    uint16_t previous;    /* offset 8 */
    uint16_t repeated;    /* offset 10; bits 8,9,10,11 */
    uint8_t timers[4];    /* offsets 12..15; first 30 then 10 ticks */
} T64VPadState;

void t64v_update_controller_states(T64VPadState state[T64V_NUM_PADS],
                                  const T64VRawPad raw[T64V_NUM_PADS],
                                  uint32_t *poll_count,
                                  uint16_t *initialized);
#endif
