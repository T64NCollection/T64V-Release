#ifndef T64V_EFFECT_BRIDGE_M842_H
#define T64V_EFFECT_BRIDGE_M842_H

#include "t64v_original_effect_registration_m841.h"
#include "t64v_effect_gameplay_routes_m840.h"

enum { T64V_EFFECT_BRIDGE_QUEUE_M842 = 32 };

typedef struct {
    uint8_t record, level, pan, priority;
} T64VEffectRequestM842;

typedef struct {
    T64VEffectEventTableM839 table;
    T64VOriginalEffectRegistrationM841 handles;
    T64VEffectRequestM842 queue[T64V_EFFECT_BRIDGE_QUEUE_M842];
    uint8_t counters[T64V_EFFECT_EVENT_CHANNELS_M839];
    unsigned next, count, configured, armed, generation;
    uint32_t last_observed, last_withheld;
    unsigned dropped_ticks, dropped_records, admitted_records, completed_records;
} T64VEffectBridgeM842;

/* Constructor, main/PCM-producer thread only, after authenticated ROM
 * effects-bank control is loaded. A fresh 82-slot initial source player
 * is required by the M841 registration validator. Effects stay DISARMED
 * until the caller explicitly enters a new eligible single-player round.
 * No audio, file I/O outside the bounded original table read, or malloc. */
int t64v_effect_bridge_open_m842(T64VRom *rom, const T64VMusicBank *effect_bank,
                                 T64VEffectBridgeM842 *out);

/* Retire pending records and source counters on Game Cancel, pause/exit
 * or any failed/incomplete round. Enter once per new round AFTER the
 * selected music render owner is initialized, never on an idle menu tick.
 * Generation increments so deferred old-round requests cannot replay. */
int t64v_effect_bridge_round_m842(T64VEffectBridgeM842 *bridge, unsigned enter);

/* Pause or temporary output suspension: retire pending requests and
 * increment generation, but preserve the original per-channel cyclic
 * counters for a real resume of the SAME round. The armed flag remains
 * set. A Game Cancel must instead call round(bridge, 0). */
int t64v_effect_bridge_suspend_m842(T64VEffectBridgeM842 *bridge);

/* Queue source-authenticated candidate effect records from a successful
 * committed gameplay tick. Caller must prove completed and active source
 * single player; music may independently be muted/paused. All other
 * original event bits are WITHHELD, never guessed. Counter changes and
 * batch admission are atomic if queue capacity is insufficient. In the
 * M842 source's three proved event bits emit at most three records/tick.
 * M844 opt-in adds only original marked-row bits3/4, up to five records
 * for an original combined event mask. The disabled M844 branch leaves
 * M843 gameplay sound behavior unchanged.
 * Returns 0 for accepted/withheld, 1 for insufficient bounded queue
 * (the whole tick is dropped), negative on invalid input unchanged. */
int t64v_effect_bridge_stage_m842(T64VEffectBridgeM842 *bridge,
                                  uint32_t original_filtered_event,
                                  unsigned completed, unsigned active_single,
                                  unsigned muted);

#ifdef T64V_MULTI_AUDIO_M961
/* M961 caller has already proved the M960 committed active multiplayer
 * context. Admit only the same verified bits0..4, not a raw scene word. */
int t64v_effect_bridge_stage_multi_m961(T64VEffectBridgeM842 *,uint32_t);
#endif

#ifdef T64V_ATTACK_AUDIO_M964
/* Caller proves regular continuing M962/M963 ownership. One combined
 * tick, only bits0..4/6/10/11, same bridge and atomic FIFO admission. */
int t64v_effect_bridge_stage_attack_m964(T64VEffectBridgeM842 *,uint32_t);
#endif

#ifdef T64V_PROGRESS_AUDIO_M966
/* Single continuing regular A/C source owner only, validated per tick. */
int t64v_effect_bridge_stage_progress_m966(T64VEffectBridgeM842 *,uint32_t);
#endif
/* Peek the next pending sound without consuming it. Return 1 when found,
 * 0 when empty, negative on invalid/unarmed input. The Vita producer calls
 * its pre-existing t64v_vita_music_session_play_effect with this request.
 * A deferred output must not call consume; it stays queued until accepted
 * or the entire round is retired. Ordinary full-pool drops are consumed.
 * Neither function plays audio or changes sample/voice state itself. */
int t64v_effect_bridge_peek_m842(const T64VEffectBridgeM842 *bridge,
                                 T64VEffectRequestM842 *out);
int t64v_effect_bridge_consume_m842(T64VEffectBridgeM842 *bridge);

#endif
