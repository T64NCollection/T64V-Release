#ifndef T64V_MULTIPLAYER_AUDIO_BOUNDARY_M960_H
#define T64V_MULTIPLAYER_AUDIO_BOUNDARY_M960_H
#include <stdint.h>
/* A read-only snapshot of the committed cold owner around ONE tick.
 * boards is the actual set of participating source boards (0x314),
 * not the current connected-controller mask. */
typedef struct {
    uint32_t state,pc,players,phase,pause,choice,roster,eliminated,boards,history,current;
} T64VMultiAudioSnapshotM960;
typedef struct {
    T64VMultiAudioSnapshotM960 before,after;
    uint32_t from_pc,next_pc,branch,mask,completed,muted;
} T64VMultiAudioBoundaryM960;
enum { T64V_MULTI_NO_START_M960=14 };
typedef struct {uint32_t effects_mask,ready_track;} T64VMultiAudioPlanM960;
static inline int t64v_multi_phase_supported_m960(uint32_t phase,uint32_t players)
{
    return players>=2U&&players<=4U&&(phase==5U||phase==7U||(phase==9U&&players==2U));
}
/* Admit verified active multiplayer bits0..4 and detect which original
 * sequence the actual READY transition requests. Require a stable and
 * fully surviving regular, Giga or Bio roster. No synthetic cue on READY.
 * Invalid input rejects without changing output. No playback, source
 * state changes, allocation, or one-shot/session lifetime management. */
int t64v_multiplayer_audio_boundary_m960(const T64VMultiAudioBoundaryM960 *,
                                          T64VMultiAudioPlanM960 *);
#endif
