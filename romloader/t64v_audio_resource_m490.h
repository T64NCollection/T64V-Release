#ifndef T64V_AUDIO_RESOURCE_M490_H
#define T64V_AUDIO_RESOURCE_M490_H
#include "t64v_audio_queue_m489.h"
/* Live resource-table header and up to 14 entries. The two words
 * at table+4+8*i are caller-provided original RAM, not ROM data. */
typedef struct {
    uint32_t disabled;       /* 800482C4 */
    uint32_t wait_flag;      /* 800482EC */
    uint32_t requested_index; /* 800482DC */
    uint32_t table_address;  /* 8013FDA4 */
    uint32_t destination;    /* 8013FDA0 */
    int16_t count;
    uint16_t reserved;
    uint32_t entries[14][2]; /* source offset, length */
} T64VAudioResourceM490;
typedef struct {
    uint32_t stop_pc,branch,call_a0,call_a1,call_a2,call_sp,call_ra;
    uint32_t saved_code,wait_message;
} T64VAudioResourceReportM490;
/* Original confirmation resource loader prefix. Branch 1 disabled
 * (common tail), 2 waiting (real queue call), 3 PI transfer entry.
 * Does not complete the wait, PI transfer or audio playback. */
int t64v_original_audio_resource_m490(
    T64VOriginalSetupStateM468 *setup,T64VOriginalUpdateHandlerEntry *entry,
    const T64VBoardConfirmM487 *confirm,const T64VAudioQueueReportM489 *queue,
    T64VBoardStartResourceM483 *audio,T64VAudioResourceM490 *live,
    T64VAudioResourceReportM490 *out);
/* Completed disabled-audio confirmation, unchanged gameplay scene.
 * Continues the common UPDATE using live RNG/global state. */
int t64v_rom_board_confirmed_finish_m491(T64VRom *rom,
    T64VOriginalSetupStateM468 *setup,T64VOriginalUpdateHandlerEntry *entry,
    const T64VBoardCreateSlotM472 *slot,const T64VAudioResourceReportM490 *load,
    T64VBoardCreateFinishM479 *result);
/* Original 0x80015190 skips the resource load for a negative music code. */
int t64v_rom_board_silent_finish_m721(T64VRom *rom,
    T64VOriginalSetupStateM468 *setup,T64VOriginalUpdateHandlerEntry *entry,
    const T64VBoardCreateSlotM472 *slot,const T64VBoardConfirmM487 *confirm,
    const T64VAudioQueueReportM489 *queue,T64VBoardCreateFinishM479 *result);
#endif
