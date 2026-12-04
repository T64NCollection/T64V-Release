#ifndef T64V_EFFECT_RESULT_BOUNDARY_M956_H
#define T64V_EFFECT_RESULT_BOUNDARY_M956_H
#include <stdint.h>

/* Source-only result admission. Caller snapshots the committed cold owner
 * before and after ONE tick and copies the actual M611 tick report.
 * This is NOT a playback owner, a scene-number heuristic or a debounce
 * based on input/score. Only the observed ordinary top-out selector10
 * and multiplayer winner selector7 boundaries are admitted. Record
 * top-out selector9 and objective selector5 remain separate follow-ups.
 * completed means the entire presentation was successful. Caller still
 * owns bounded per-frame capture/retirement and one-time consumption.
 */
typedef struct {
    uint32_t before_state,after_state;
    uint32_t before_pc,after_pc,report_from_pc,report_next_pc;
    uint32_t before_players,after_players,before_phase,after_phase;
    uint32_t before_pause,after_pause,result_selector,branch;
    uint32_t previous_history,committed_history,previous_current,committed_current;
    uint32_t filtered_event,completed,muted;
} T64VEffectResultBoundaryM956;

/* Output only the verified result bit, or zero for withheld/suppressed
 * events. Reject malformed/inconsistent inputs without changing output.
 * A valid candidate may still be withheld by original history filtering.
 * Does not emit PCM, change counters, reset sessions or read the ROM.
 */
int t64v_effect_result_boundary_m956(const T64VEffectResultBoundaryM956 *,
                                     uint32_t *eligible_mask);
#endif
