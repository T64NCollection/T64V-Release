#include "t64v_survivor_audio_boundary_m962.h"
#include "t64v_board_buffers_internal.h"
#include "t64v_rom_reader.h"
static unsigned population(uint32_t n)
{
    unsigned count=0;for(;n;n>>=1)count+=n&1U;return count;
}
static int roster_valid(const T64VMultiAudioSnapshotM960 *s,uint32_t dead)
{
    return s->state==3&&t64v_multi_phase_supported_m960(s->phase,s->players)&&
        s->roster<=15&&population(s->roster)==s->players&&
        s->roster==s->boards&&s->choice<=5&&s->eliminated==dead&&
        !(dead&~s->roster)&&population(s->roster^dead)>=2;
}
int t64v_survivor_audio_scope_m962(const T64VMultiAudioSnapshotM960 *s,uint32_t dead)
{
    return s&&roster_valid(s,dead)&&s->pc==0x800151b0U&&
        (!s->pause||(s->pause<=4&&(s->roster&(1U<<(s->pause-1)))));
}
int t64v_survivor_audio_boundary_m962(const T64VSurvivorAudioBoundaryM962 *in,
                                     T64VMultiAudioPlanM960 *out)
{
    if(!in||!out||!t64v_board_buffers_disjoint((const T64VBoardBuffer[]){
        {in,sizeof *in},{out,sizeof *out}},2))return T64V_ROM_ERR_PARAM;
    const T64VMultiAudioBoundaryM960 *e=&in->event;
    const T64VMultiAudioSnapshotM960 *b=&e->before,*a=&e->after;
    if(e->completed>1||e->muted>1||
       ((e->mask|b->history|a->history|b->current|a->current)&~UINT32_C(0x7fff))||
       in->dead_before>15||in->dead_after>15)return T64V_ROM_ERR_PARAM;
    T64VMultiAudioPlanM960 next={0,T64V_MULTI_NO_START_M960};
    if(!e->completed||e->muted||!roster_valid(b,in->dead_before)||
       !roster_valid(a,in->dead_after)||b->roster!=a->roster||
       b->choice!=a->choice||(b->eliminated&~a->eliminated))goto done;
    if(!b->eliminated&&!a->eliminated)
        return t64v_multiplayer_audio_boundary_m960(e,out);
    /* Never normalize a READY or result transition into active play.
     * Only the already-proved continuing active dispatcher may use
     * the original M960 report checks, after actual survivor ownership
     * has been proved above. This changes no source state or counters. */
    if(b->pc!=0x800151b0U||a->pc!=0x800151b0U||b->pause||a->pause)goto done;
    T64VMultiAudioBoundaryM960 proved=*e;
    proved.before.eliminated=proved.after.eliminated=0;
    return t64v_multiplayer_audio_boundary_m960(&proved,out);
done:
    *out=next;return T64V_ROM_OK;
}
