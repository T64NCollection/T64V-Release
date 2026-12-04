#ifndef T64V_SURVIVOR_AUDIO_BOUNDARY_M962_H
#define T64V_SURVIVOR_AUDIO_BOUNDARY_M962_H
#include "t64v_multiplayer_audio_boundary_m960.h"
/* Actual participating board 0x32a flags, independent of the scene's
 * eliminated mask. Roster remains the original joined board set. */
typedef struct {
    T64VMultiAudioBoundaryM960 event;
    uint32_t dead_before,dead_after;
} T64VSurvivorAudioBoundaryM962;
/* A continuing regular multiplayer owner may survive monotonic losses,
 * provided >=2 players remain and scene/board elimination agree. Pause
 * is allowed only for a joined owner, not a connected unjoined pad. */
int t64v_survivor_audio_scope_m962(const T64VMultiAudioSnapshotM960 *,uint32_t);
int t64v_survivor_audio_boundary_m962(const T64VSurvivorAudioBoundaryM962 *,
                                      T64VMultiAudioPlanM960 *);
#endif
