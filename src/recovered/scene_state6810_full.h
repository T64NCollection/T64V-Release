#ifndef T64V_SCENE_STATE6810_FULL_H
#define T64V_SCENE_STATE6810_FULL_H

#include "scene_state6810_entry.h"
#include "scene_state6810_downstream.h"

/* Original Japanese N64 Tetris64 shared raw internal
 * scene6/8/10 FULL original handler0x8001FD18..0x800200E4
 * as composition of independently MIPS-verified M31
 * COMMON ENTRY and M32 MODE/COMMON completion source.
 * No original external callback bodies are recovered.
 * The source callback stage disambiguates identical
 * original callback 0x8001DC08 at entry/mode paths.
 */
enum T64VOriginal6810CallStage {
    T64V_6810_STAGE_ENTRY=1,
    T64V_6810_STAGE_DOWNSTREAM=2
};
typedef void (*T64VOriginal6810FullInvoke)(
    void *opaque,int source_stage,int source_call_kind,
    T64VOriginalScene6810Entry *source_live,
    T64VOriginal6810Args meaningful_source_args);

/* Caller supplies original incoming a3 flags from ACTUAL
 * M27 reducer and explicit original signed32 stack28
 * saved/caller-owned value. Neither is guessed mode data.
 * Returns total original external calls or negative
 * for invalid args/unsafe signed dynamic RAM indexing.
 * Negative indexed-range refusal can occur AFTER
 * original callbacks; this limited native source
 * guard intentionally does NOT roll back their effects.
 */
int t64v_original_scene6810_full(
    T64VOriginalScene6810Entry *source_live,
    uint32_t original_input_flags,
    int32_t original_caller_stack28,
    T64VOriginal6810FullInvoke callback,void *opaque);
#endif
