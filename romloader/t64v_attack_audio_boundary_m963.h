#ifndef T64V_ATTACK_AUDIO_BOUNDARY_M963_H
#define T64V_ATTACK_AUDIO_BOUNDARY_M963_H
#include "t64v_survivor_audio_boundary_m962.h"
#define T64V_ATTACK_EXTRA_MASK_M963 UINT32_C(0xc40)
#define T64V_MULTI_EFFECT_MASK_M964 UINT32_C(0xc5f)
/* Source-only extra sound admission for regular continuing multiplayer.
 * Bit6=blocked interaction; bit10=changed target; bit11=credit transfer.
 * These source groups are also used in other contexts. Require M962
 * committed living-board ownership, no pause, active branch1 and
 * authenticated post-filter report. No input inference or PCM service. */
int t64v_attack_audio_boundary_m963(const T64VSurvivorAudioBoundaryM962 *,
                                     uint32_t *);
#endif
