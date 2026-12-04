#ifndef T64V_ORIGINAL_SCENE_STATES1217_H
#define T64V_ORIGINAL_SCENE_STATES1217_H

/* Original Japanese Nintendo64 Tetris64 raw internal scene states12..17.
 * Recovers FULL source0x80020158..0x800202D4 including the
 * 6-way ORIGINAL ROM jump-table dispatch0x8004B1BC.
 * Source returns through common 0x800202D8.
 * Owner Nintendo ROM, original table bytes, game assets
 * and external Nintendo function implementations are
 * NEVER part of the program or public/private source.
 */
#include <stdint.h>
typedef struct {
    uint8_t scene_ram[128];  /* original N64 0x800DEA20 */
    uint8_t runtime_input[60]; /* original source0x8004E428 */
    uint32_t auxiliary_busy; /* 0x80042EE8 */
    uint32_t scene17_phase; /* 0x800469CC */
    uint32_t output_pending; /* 0x800DD550 */
    uint32_t global_event; /* 0x800DEB98, callback can mutate */
    uint32_t dispatch_token; /* 0x800C82A4, outer dispatcher SW0 */
} T64VOriginalScene1217;
typedef struct {
    uint32_t a0,a1,a2,a3;
} T64VOriginalScene1217Args;
enum T64VOriginalScene1217Call {
    T64V_SCENE1217_INPUT_OR_ADVANCE=1, /* original0x8001D0D4 */
    T64V_SCENE1217_STATE12=2, /* 0x8001D2E8 */
    T64V_SCENE1217_STATE13=3, /* 0x8001D30C */
    T64V_SCENE1217_STATE14=4, /* 0x8001D330 */
    T64V_SCENE1217_STATE15=5, /* 0x8001D354 */
    T64V_SCENE1217_STATE16=6, /* 0x8001D378 */
    T64V_SCENE1217_STATE17_COMPLETE=7, /* 0x8001D08C */
    T64V_SCENE1217_TRANSITION=8 /* 0x8000E554 */
};
/* Callback may alter ANY caller-supplied live scene/global state.
 * All Nintendo callback bodies still UNRECOVERED and supplied
 * as identical controlled hooks in original N64 MIPS/native tests.
 * Args expose only source-meaningful a0; others undefined by
 * these original JAL callsites and are zero placeholders.
 */
typedef void (*T64VOriginalScene1217Invoke)(
    void *opaque,int original_call,
    T64VOriginalScene1217 *live,
    T64VOriginalScene1217Args meaningful_args);

int16_t t64v_scene1217_get_s16(
    const T64VOriginalScene1217 *state,unsigned offset);
void t64v_scene1217_put_s16(
    T64VOriginalScene1217 *state,unsigned offset,int16_t value);

/* flags is original source a3 from ACTUAL source M27
 * 60-byte LIVE runtime input reducer, NOT inferred
 * Nintendo button meanings.
 * Validity checks reject NULL before callbacks/mutation.
 * Returns number of original external JAL callbacks, or
 * -1 on invalid args. All index states are handled:
 * 12..17 dispatch their original inner source ROM sites,
 * unsupported post-callback signed indices simply exit.
 */
int t64v_original_scene1217(
    T64VOriginalScene1217 *state,uint32_t flags,
    T64VOriginalScene1217Invoke callback,void *opaque);
#endif
