#include "t64v_multiplayer_audio_boundary_m960.h"
#include "t64v_board_buffers_internal.h"
#include "t64v_rom_reader.h"
#include "../src/recovered/scene4_original_mode_code.h"
static unsigned population(uint32_t n)
{
    unsigned count=0;for(;n;n>>=1)count+=n&1U;return count;
}
int t64v_multiplayer_audio_boundary_m960(const T64VMultiAudioBoundaryM960 *in,
                                          T64VMultiAudioPlanM960 *out)
{
    if(!in||!out||!t64v_board_buffers_disjoint((const T64VBoardBuffer[]){
         {in,sizeof *in},{out,sizeof *out}},2))return T64V_ROM_ERR_PARAM;
    const T64VMultiAudioSnapshotM960 *b=&in->before,*a=&in->after;
    if(in->completed>1||in->muted>1||
       ((in->mask|b->history|a->history|b->current|a->current)&~UINT32_C(0x7fff)))
        return T64V_ROM_ERR_PARAM;
    T64VMultiAudioPlanM960 next={0,T64V_MULTI_NO_START_M960};
    if(!in->completed||in->muted||b->state!=3||a->state!=3||
       !t64v_multi_phase_supported_m960(b->phase,b->players)||
       a->phase!=b->phase||a->players!=b->players||b->roster>15||
       population(b->roster)!=b->players||a->roster!=b->roster||
       a->boards!=b->roster||b->boards!=b->roster||
       b->eliminated||a->eliminated||a->choice!=b->choice||b->choice>5||
       a->pause||a->pc!=0x800151b0U)goto done;
    const int active=b->pc==0x800151b0U&&!b->pause;
    const int ready=b->pc==0x80015150U&&b->pause==1;
    if(!active&&!ready)goto done;
    if(in->from_pc!=b->pc||in->next_pc!=a->pc||
       b->current||a->current||a->history!=in->mask||
       (in->mask&b->history)||in->branch!=(active?1U:0U))
        return T64V_ROM_ERR_PARAM;
    if(active)
        next.effects_mask=in->mask&UINT32_C(0x1f);
    else {
        /* In the observed real READY boundary the source consumer
         * emitted no effect; do not admit an unverified combination. */
        if(in->mask)return T64V_ROM_ERR_PARAM;
        const int track=t64v_original_scene4_mode_code((uint16_t)b->roster,
            (int16_t)b->choice,(int16_t)b->phase);
        if(track!=(b->phase==9?10:b->phase==7?11:12))return T64V_ROM_ERR_PARAM;
        next.ready_track=(uint32_t)track;
    }
done:
    *out=next;return T64V_ROM_OK;
}
