#ifndef T64V_SCENE_STATE6810_DOWNSTREAM_H
#define T64V_SCENE_STATE6810_DOWNSTREAM_H
#include "scene_state6810_entry.h"
#include <stdint.h>

/* ORIGINAL Japanese N64 Tetris64 internal scene6/8/10
 * MODE body 0x8001FDC0..0x800200AC plus COMMON
 * original completion0x800200B0..0x800200E4.
 * This source module is composed AFTER previously
 * proven M31 common ENTRY (or runs COMMON only).
 * External callback implementations not recovered.
 * Scene indices are INTERNAL, not named menus.
 */
enum T64VOriginal6810DownstreamCall {
    T64V_6810_DS_NEGATIVE_WAIT=1, /* N64 0x8001DC08 */
    T64V_6810_DS_INPUT_REFRESH=2, /* 0x8001D078 */
    T64V_6810_DS_INPUT_ACTIVE0=3, /* 0x8001DDFC */
    T64V_6810_DS_INPUT_IDLE0=4, /* 0x8001DE88 */
    T64V_6810_DS_ADVANCE=5, /* 0x8001D39C */
    T64V_6810_DS_STATE1_NONZERO=6, /* 0x8001EBE4 */
    T64V_6810_DS_INPUT_ACTIVE1=7, /* 0x8001DF80 */
    T64V_6810_DS_INPUT_IDLE1=8, /* 0x8001DFE0 */
    T64V_6810_DS_INPUT_ACTIVE2=9, /* 0x8001E098 */
    T64V_6810_DS_INPUT_IDLE2=10, /* 0x8001E0DC */
    T64V_6810_DS_INPUT_ACTIVE3=11, /* 0x8001D25C */
    T64V_6810_DS_INPUT_IDLE3=12, /* 0x8001F264 */
    T64V_6810_DS_FINISH3=13, /* 0x8001F360 */
    T64V_6810_DS_TRANSITION=14 /* 0x8000E554 */
};
typedef struct {
    uint32_t a0,a1,a2,a3;
} T64VOriginal6810Args;
typedef void (*T64VOriginal6810DownstreamInvoke)(
    void *opaque,int original_callback,
    T64VOriginalScene6810Entry *live_state,
    T64VOriginal6810Args meaningful_args);

/* Source original initial_stack28 is a caller-provided
 * original MIPS 0x1C(sp) signed32 input. This original
 * stack slot is read in the MODE0 source handler,
 * but is not established by the common entry itself.
 * It is an explicit synthetic controlled state
 * in parity tests; NOT guessed Nintendo player data.
 *
 * next must come from M31 original mode or completion
 * boundary. effective_flags original source M31 a3,
 * potentially overridden by selected input slot.
 * All source callback side effects supplied externally.
 * Returns number of original downstream callbacks,
 * or -1 invalid args/next and -2 unsafe original
 * indexed scene RAM access. The original N64 source
 * has no bounds check. -2 may occur AFTER callbacks;
 * no transactional state rollback is promised.
 */
int t64v_original_scene6810_downstream(
    T64VOriginalScene6810Entry *state,
    int original_next,uint32_t effective_flags,
    int32_t original_caller_stack28,
    T64VOriginal6810DownstreamInvoke callback,void *opaque);
#endif
