#include "t64v_attack_audio_boundary_m963.h"
#include "t64v_board_buffers_internal.h"
#include "t64v_rom_reader.h"
int t64v_attack_audio_boundary_m963(const T64VSurvivorAudioBoundaryM962 *in,
                                     uint32_t *out)
{
    if(!in||!out||!t64v_board_buffers_disjoint((const T64VBoardBuffer[]){
        {in,sizeof *in},{out,sizeof *out}},2))return T64V_ROM_ERR_PARAM;
    T64VMultiAudioPlanM960 verified;
    int rc=t64v_survivor_audio_boundary_m962(in,&verified);
    if(rc)return rc;
    const T64VMultiAudioBoundaryM960 *e=&in->event;
    const T64VMultiAudioSnapshotM960 *b=&e->before,*a=&e->after;
    uint32_t mask=0;
    if(e->completed&&!e->muted&&
       t64v_survivor_audio_scope_m962(b,in->dead_before)&&
       t64v_survivor_audio_scope_m962(a,in->dead_after)&&
       !b->pause&&!a->pause&&b->phase==a->phase&&b->roster==a->roster&&b->choice==a->choice&&
       !(b->eliminated&~a->eliminated)&&e->branch==1&&
       e->from_pc==b->pc&&e->next_pc==a->pc)
        mask=e->mask&UINT32_C(0xc40);
    *out=mask;return T64V_ROM_OK;
}
