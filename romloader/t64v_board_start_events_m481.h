#ifndef T64V_BOARD_START_EVENTS_M481_H
#define T64V_BOARD_START_EVENTS_M481_H
#include "t64v_board_start_tail_m480.h"
/* Original audio request RAM: 82 eight-byte records fit between
 * 80143440 and 801436D0. Configuration is caller-owned live RAM,
 * including float bit patterns, not synthesized audio or ROM media. */
#define T64V_M481_AUDIO_RECORDS 82U
typedef struct {
    uint32_t disabled; /* 800482C4 */
    int16_t limit; /* signed halfword at live 8013FD94 pointee+14 */
    uint8_t counters[15],moduli[15],bases[15];
    uint32_t gain_bits[15];
    uint8_t records[T64V_M481_AUDIO_RECORDS][8];
    int16_t ids[T64V_M481_AUDIO_RECORDS]; /* live 8013FD98 pointee */
} T64VBoardStartAudioM481;
typedef struct {
    uint32_t event_calls,paired_calls,stop_pc;
    int32_t old_mapping,new_mapping,last_event_return;
} T64VBoardStartEventsM481;
/* Actual event loop and two source mapping calls. Stop before
 * resource transition JAL 203B8 or 203CC, or at 203D4 if none.
 * Negative event masks are unsupported (original arithmetic shift
 * would not terminate). Invalid runtime audio bounds fail atomically. */
int t64v_rom_board_start_events_m481(T64VRom *rom,
    const T64VOriginalSetupStateM468 *setup,T64VOriginalUpdateHandlerEntry *entry,
    const T64VBoardStartTailM480 *tail,T64VBoardStartAudioM481 *audio,
    T64VBoardStartEventsM481 *out);
#endif
