#ifndef T64V_VITA_MUSIC_SILENCE_M843_H
#define T64V_VITA_MUSIC_SILENCE_M843_H
#include "t64v_vita_music_session.h"
#include "t64v_music_silent_owner_m843.h"

/* Opt-in SILENCE READY selection. Creates no new output worker:
 * the usual session_service starts one on demand after select,
 * and the original bank B1 effect samples enter that same player.
 * Repeated selection in the same round is a no-op. */
int t64v_vita_music_session_effects_only_m843(T64VVitaMusicSession *session,
    T64VRom *rom, const T64VMusicBank *bank, unsigned tempo_us);
#endif
