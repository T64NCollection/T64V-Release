#ifndef T64V_SCENE1217_SIMPLE_CALLBACKS_H
#define T64V_SCENE1217_SIMPLE_CALLBACKS_H

#include "scene_states1217.h"

/* Seven original owner N64 source callees of the raw scene12..17
 * shared dispatcher. Their live LW resource-source GLOBALS are
 * supplied by the N64 runtime, never embedded as Nintendo ROM data.
 *
 * original source RAM addresses in order:
 * 0: 0x80041D40 (state17 complete)
 * 1: 0x80041D48 (input/advance)
 * 2: 0x80042290 (raw scene12)
 * 3: 0x80042298 (raw scene13)
 * 4: 0x8004229C (raw scene14)
 * 5: 0x800422A4 (raw scene15)
 * 6: 0x800422A8 (raw scene16)
 */
typedef struct {
    uint32_t live_source_words[7];
    uint32_t output_resource; /* original N64 global 0x800DD554 */
} T64VOriginalScene1217Resources;

/* Original N64 simple JAL callees 0x8001D0D4,
 * 0x8001D2E8..0x8001D378, 0x8001D08C.
 * Each modifies LIVE scene RAM and output_resource exactly.
 * Does not implement original external transition0x8000E554.
 * Returns 0 if handled, -1 on invalid arguments/code, without
 * mutation on failure.
 */
int t64v_original_scene1217_simple_apply(
    T64VOriginalScene1217 *scene,
    T64VOriginalScene1217Resources *resources,
    int original_call);

typedef struct {
    T64VOriginalScene1217Resources *resources;
    T64VOriginalScene1217Invoke transition_callback;
    void *transition_opaque;
    unsigned simple_call_count;
    unsigned transition_call_count;
    int error;
} T64VOriginalScene1217SimpleContext;

/* M34 callback adapter; only scene12..17 simple callees are
 * native. Original external0x8000E554 remains caller supplied.
 * Caller must validate all context pointers before running M34.
 */
void t64v_original_scene1217_simple_invoke(
    void *opaque,int original_call,
    T64VOriginalScene1217 *scene,
    T64VOriginalScene1217Args args);

#endif
