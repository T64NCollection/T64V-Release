#include "t64v_effect_result_boundary_m956.h"
#include "t64v_board_buffers_internal.h"
#include "t64v_multiplayer_audio_boundary_m960.h"
#include "t64v_rom_reader.h"

int t64v_effect_result_boundary_m956(const T64VEffectResultBoundaryM956 *in,
                                     uint32_t *eligible_mask)
{
    if (!in || !eligible_mask ||
        !t64v_board_buffers_disjoint((const T64VBoardBuffer[]){
            {in,sizeof *in},{eligible_mask,sizeof *eligible_mask}},2))
        return T64V_ROM_ERR_PARAM;
    if (in->completed>1U || in->muted>1U ||
        ((in->previous_history|in->committed_history|
          in->previous_current|in->committed_current|in->filtered_event)&~UINT32_C(0x7fff)))
        return T64V_ROM_ERR_PARAM;

    uint32_t result=0;
    if (in->completed && !in->muted &&
        in->before_state==3 && in->after_state==3 &&
        in->before_pc==0x800151b0U && in->after_pc==0x800153f4U &&
        in->before_phase==in->after_phase &&
        in->before_pause==0 && in->after_pause==0 &&
        in->before_players==in->after_players &&
        in->branch==2) {
        uint32_t bit=0;
        if (in->before_phase==5 && in->before_players==1 && in->result_selector==10)
            bit=0x200U;
        else if (t64v_multi_phase_supported_m960(in->before_phase,in->before_players) &&
                 in->result_selector==7)
            bit=0x100U;
        if (bit) {
            /* M480 post-filter mask is saved to history by the real
             * following M485 worker dispatch; current event is cleared.
             * Do not recreate a bit suppressed by that original gate.
             * Conflicting result bits and stale reports are not valid
             * inputs for this deliberately bounded source ownership.
             */
            if (in->report_from_pc!=in->before_pc ||
                in->report_next_pc!=in->after_pc ||
                in->previous_current || in->committed_current ||
                in->committed_history!=in->filtered_event ||
                (in->filtered_event&in->previous_history) ||
                (in->filtered_event&(0x300U^bit)))
                return T64V_ROM_ERR_PARAM;
            result=in->filtered_event&bit;
        }
    }
    *eligible_mask=result;
    return T64V_ROM_OK;
}
