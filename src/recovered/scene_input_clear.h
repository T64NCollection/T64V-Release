#ifndef T64V_ORIGINAL_SCENE_INPUT_CLEAR_H
#define T64V_ORIGINAL_SCENE_INPUT_CLEAR_H
#include <stdint.h>
#include "scene_states1217.h"
#include "scene1217_simple_callbacks.h"

/* Original Japanese N64 source 0x8000E554..0x8000E598.
 * Four calls to 0x8000E4DC..0x8000E550, one for each 16B
 * input record starting at N64 RAM 0x8004E428.
 * All 64 bytes are LIVE original N64 runtime RAM, never ROM data.
 */
#define T64V_ORIGINAL_INPUT_SLOTS_BYTES 64U

/* Original function accepts arbitrary 32-bit a0 mask, not only
 * the source scene transition callsite's literal 15.
 * Exact original four-slot byte/halfword changes.
 * Returns -1 with no mutation on NULL.
 */
int t64v_original_four_slot_input_clear(
    uint8_t slots[T64V_ORIGINAL_INPUT_SLOTS_BYTES],
    uint32_t mask);

int t64v_original_one_slot_input_clear(uint8_t slots[64], uint32_t mask, unsigned port);

/* The M34 scene state holds 60B LIVE input (all source input reducer
 * offsets). Original four-slot helper accesses 64B. The remaining
 * four bytes are caller-owned, not silently omitted or fabricated.
 * Original M35 resource source words also remain live caller-owned.
 */
typedef struct {
    T64VOriginalScene1217Resources *resources;
    uint8_t *runtime_input_tail4; /* original RAM 0x8004E464..67 */
    unsigned simple_calls;
    unsigned input_clear_calls;
    int error;
} T64VOriginalScene1217CompleteContext;

/* Fully implements M34 scene12..17's eight original
 * scene callbacks 1..8, with source actual 0x8000E554
 * when callback8 is called with original a0=15.
 * Does NOT resolve upstream scene initialization,
 * original worker scheduling or N64 game simulation Hz.
 */
void t64v_original_scene1217_complete_invoke(
    void *opaque,int original_call,
    T64VOriginalScene1217 *scene,
    T64VOriginalScene1217Args original_args);

#endif
