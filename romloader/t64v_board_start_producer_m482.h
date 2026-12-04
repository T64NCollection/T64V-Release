#ifndef T64V_BOARD_START_PRODUCER_M482_H
#define T64V_BOARD_START_PRODUCER_M482_H
#include "t64v_board_start_events_m481.h"
#include "../src/recovered/scene_dispatch_composed.h"
/* Original common producer suffix, from 203D4 through dispatcher return.
 * Supports scene5/7/9 when M481 needs no further resource transition
 * or M483 has completed the old-resource transition (both stop PCs
 * must be 203D4; original mapping pair remains unchanged).
 * Four genuine M351 graph nodes and one terminal sentinel required.
 * Each node is matched to a completed board by its decoded guest address.
 * Caller owns graph and encoded buffers; no original scheduler is run. */
typedef struct {
    uint32_t stop_pc,return_sp,encoded_boards,encoded_scene_bytes;
} T64VBoardStartProducerM482;
int t64v_original_board_start_producer_m482(
    const T64VOriginalSetupStateM468 *setup,T64VOriginalUpdateHandlerEntry *entry,
    const T64VBoardCreateSlotM472 *slot,const T64VBoardStartEventsM481 *events,
    T64VOriginalSceneDispatchComposed *producer,T64VBoardStartProducerM482 *out);
#endif
