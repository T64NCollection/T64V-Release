#include "t64v_progress_audio_boundary_m966.h"
#include "t64v_board_buffers_internal.h"
#include "t64v_rom_reader.h"
int t64v_progress_scope_m966(const T64VProgressSnapshotM966 *s)
{
    if(!s)return 0;
    return s->state==3&&s->pc==0x800151b0U&&s->players==1&&s->phase==5&&
        (s->roster==1||s->roster==2||s->roster==4||s->roster==8)&&
        s->boards==s->roster&&!s->dead&&!s->pause&&s->choice<=5&&
        s->category==0&&(s->type==1||s->type==3);
}
int t64v_progress_audio_boundary_m966(const T64VProgressBoundaryM966 *in,uint32_t *out)
{
    if(!t64v_board_buffers_disjoint((const T64VBoardBuffer[]){{in,sizeof *in},{out,sizeof *out}},2))
        return T64V_ROM_ERR_PARAM;
    const T64VProgressSnapshotM966 *b=&in->before,*a=&in->after;
    if(in->completed>1||in->muted>1||
       ((b->current|a->current|b->history|a->history|in->mask)&~UINT32_C(0x7fff)))
        return T64V_ROM_ERR_PARAM;
    uint32_t result=0;
    if(!in->completed||in->muted||!t64v_progress_scope_m966(b)||!t64v_progress_scope_m966(a)||
       b->roster!=a->roster||b->choice!=a->choice||b->type!=a->type)goto done;
    if(in->from_pc!=b->pc||in->next_pc!=a->pc||in->branch!=4||
       b->current||a->current||a->history!=in->mask||(b->history&in->mask))
        return T64V_ROM_ERR_PARAM;
    /* The natural A/C observations reach the progress epilogue on a
     * state3 tick after line progress commit. Prove the timer edge,
     * current increment and exact original high-water formula.
     * Broader special-mode or other-state edges remain withheld. */
    if((in->mask&0x80U)&&b->board_state==3&&a->board_state==3&&
       b->enabled==1&&a->enabled==1&&b->pending==1&&b->timer==1&&a->timer==3&&
       b->base>=0&&b->base<=30&&a->base==b->base&&
       b->progress_current>=0&&b->progress_current<9999&&
       b->lines==a->lines&&b->lines<=9999&&b->lines>b->progress_current&&
       a->progress_current==b->progress_current+1&&
       a->pending==(a->progress_current<a->lines)&&
       a->progress==a->base+a->progress_current/10&&
       b->progress>=0&&a->progress>b->progress)
        result|=0x80U;
    /* Natural C-Type stage4->5 row scheduling (before row insertion).
     * Same stage, threshold reached, one pending row and reset piece
     * counter. Do not confuse it with a subsequent already-state5 tick. */
    unsigned threshold=b->stage==0?6:b->stage==2?16:b->stage==4?12:0;
    if((in->mask&0x1000U)&&b->type==3&&b->board_state==4&&a->board_state==5&&
       threshold&&b->stage==a->stage&&b->pieces>=(int32_t)threshold&&b->pieces<=32767&&
       a->pieces==0&&!b->pending_rows&&a->pending_rows==1)
        result|=0x1000U;
done:
    *out=result;return 0;
}
