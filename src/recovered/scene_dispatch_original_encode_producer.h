#ifndef T64V_SCENE_DISPATCH_ORIGINAL_ENCODE_PRODUCER_H
#define T64V_SCENE_DISPATCH_ORIGINAL_ENCODE_PRODUCER_H
#include "scene_dispatch_composed.h"
/* Original Japanese N64 scene producer suffix 0x8002045C..0x800204C0.
 * Source walks original owner root+4 linked nodes, encoding each visited
 * nonterminal node +12 decoded source into node +8 encoded destination
 * through original 0x8000CEC0. Then encodes the source live 360B scene
 * 0x800DEA20 into original frame input 0x800DE8B8. Native uses EXACT
 * source-equivalent M346 encoder, now independently original-ROM verified.
 * Source node owner/table is caller-controlled bounded virtual graph;
 * no allocation, automatic scene resets, ROM media or game-mode launch. */
int t64v_original_scene_dispatch_encode_producer(
    T64VOriginalSceneDispatchComposed *state);
#endif
