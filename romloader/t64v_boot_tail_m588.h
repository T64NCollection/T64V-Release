#ifndef T64V_BOOT_TAIL_M588_H
#define T64V_BOOT_TAIL_M588_H
#include "t64v_boot_worker_m580.h"
/* Original common dispatcher tail 202D8..2045C, restricted to the
 * silent startup path (audio disabled, phases 0..3, no audio stop).
 * Music/event requests are source-equivalent no-ops in this domain.
 * Enabled audio and resource transition services are not implemented. */
int t64v_boot_tail_m588(T64VRom *,T64VBootWorkerM580 *,uint32_t history);
/* Extended silent path, phase4 admitted; audio status explicitly 0. */
int t64v_boot_tail_silent_m601(T64VRom *,T64VBootWorkerM580 *,uint32_t history);
int t64v_boot_tail_silent_m603(T64VRom *,T64VBootWorkerM580 *,uint32_t history);
#endif
