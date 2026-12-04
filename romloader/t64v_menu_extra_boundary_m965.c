#include "t64v_menu_extra_boundary_m965.h"
#include "t64v_board_buffers_internal.h"
#include "t64v_rom_reader.h"
static unsigned half(const uint8_t *s,unsigned off)
{return ((unsigned)s[off]<<8)|s[off+1];}
static int setup_phase(unsigned p){return p==6||p==8||p==10;}
int t64v_menu_extra_snapshot_m965(const uint8_t *s,size_t size,uint32_t flags,T64VMenuExtraSnapshotM965 *out)
{
    if(size<360||!t64v_board_buffers_disjoint((const T64VBoardBuffer[]){{s,size},{out,sizeof *out}},2))
        return T64V_ROM_ERR_PARAM;
    T64VMenuExtraSnapshotM965 n={0};
    n.stage=half(s,44);n.mode=half(s,40);n.joined=half(s,64);n.flags=flags;
    n.choice=n.mode<=2?half(s,46+2*n.mode):UINT32_MAX;
    if(n.mode<=2&&n.choice==0&&n.stage==2&&half(s,20)==6+2*n.mode){
        unsigned slot=half(s,62),type=half(s,52+2*n.mode);
        if(slot<4&&type<3){
            unsigned base=72+64*slot,row=s[base+62];
            unsigned list=n.mode==1&&!(type&1U)?2U*row:row;
            unsigned rows=1U+(n.mode==1)+(type==1);
            const unsigned counts[]={31,6,7};
            if(row<rows&&list<3){
                unsigned off=base+26+9*n.mode+3*type+list;
                n.setting[slot]=(T64VMenuSettingM965){off,counts[list],s[off]};
            }
        }
    }else if(n.mode==0&&n.choice==1&&n.stage==1&&half(s,20)==6&&n.joined<=15){
        for(unsigned i=0;i<4;++i)if(n.joined&(1U<<i)){
            unsigned base=72+64*i,row=s[base+62];
            if((s[base+63]&6U)==2U&&row<2){
                unsigned off=base+53+row;
                n.setting[i]=(T64VMenuSettingM965){off,row?6:31,s[off]};
            }
        }
    }
    *out=n;return 0;
}
static int explicit_back(uint32_t f){return (f&0xd000U)==0x4000U;}
static int settings_changed(const T64VMenuExtraSnapshotM965 *b,const T64VMenuExtraSnapshotM965 *a,unsigned flags)
{
    if(b->stage!=a->stage||b->mode!=a->mode||b->choice!=a->choice||
       b->joined!=a->joined||b->joined>15||!(flags&0x300U)||
       (flags&0x9400U)||(flags&0x300U)==0x300U)return 0;
    unsigned changed=0,valid=0;
    for(unsigned i=0;i<4;++i){
        T64VMenuSettingM965 p=b->setting[i],q=a->setting[i];
        if(p.offset!=q.offset||p.count!=q.count)return 0;
        if(!p.count){if(p.offset||p.value||q.value)return 0;continue;}
        if(p.offset<72+64*i||p.offset>=136+64*i||
           (p.count!=31&&p.count!=6&&p.count!=7)||
           p.value>=p.count||q.value>=p.count)return 0;
        ++valid;
        if(p.value==q.value)continue;
        unsigned next=(flags&0x100U)?(p.value+1)%p.count:(p.value+p.count-1)%p.count;
        if(q.value!=next)return 0;
        ++changed;
    }
    return changed==1&&(b->choice==1||valid==1);
}
int t64v_menu_extra_boundary_m965(const T64VMenuExtraBoundaryM965 *in,uint32_t *out)
{
    if(!t64v_board_buffers_disjoint((const T64VBoardBuffer[]){{in,sizeof *in},{out,sizeof *out}},2))
        return T64V_ROM_ERR_PARAM;
    const T64VEffectMenuBoundaryM958 *e=&in->boundary;
    const T64VMenuExtraSnapshotM965 *b=&in->before,*a=&in->after;
    uint32_t old=0,mask=0;
    int rc=t64v_effect_menu_boundary_m958(e,&old);
    if(rc)return rc;
    if(!e->completed||e->muted||e->before_pause||e->after_pause)goto done;
    if(e->before_state==1&&e->after_state==1&&
       !e->before_pc&&!e->after_pc&&e->before_phase==e->after_phase&&
       setup_phase(e->before_phase)&&e->dispatched_scene==(int32_t)e->before_phase&&
       e->after_current==0x4000U&&
       ((b->choice==0&&b->stage==2&&b->mode<=2&&e->before_phase==6+2*b->mode)||
        (b->choice==1&&b->stage==1&&b->mode==0&&e->before_phase==6))){
        if(settings_changed(b,a,in->input_flags))mask=0x4000U;
    }else if(e->before_state==3&&e->before_pc==0x8001fd18U&&setup_phase(e->before_phase)&&
       e->after_state==3&&e->filtered_event==0x40U&&explicit_back(b->flags)&&
       b->mode==a->mode&&b->choice==a->choice&&b->joined<=15&&a->joined<=15){
        if(e->from_pc!=e->before_pc||e->next_pc!=e->after_pc||
           e->before_current||e->after_current||e->after_history!=e->filtered_event||
           (e->before_history&e->filtered_event))return T64V_ROM_ERR_PARAM;
        if(in->branch==3&&e->after_pc==e->before_pc&&e->after_phase==e->before_phase&&
           b->stage==1&&a->stage==0&&b->joined==a->joined)mask=0x40U;
        else if(in->branch==3&&e->after_pc==0x8001fa70U&&e->after_phase==4&&
           b->stage==0&&a->stage==0&&b->joined==a->joined)mask=0x40U;
        else if(in->branch==6&&e->after_pc==e->before_pc&&e->before_phase==6&&e->after_phase==6&&
           b->mode==0&&b->choice==1&&b->stage==1&&a->stage==1&&
           !(a->joined&~b->joined)){
            unsigned removed=b->joined^a->joined;
            if(removed&&!(removed&(removed-1)))mask=0x40U;
        }
    }else if(e->before_state==3&&e->before_pc==0x8001fa70U&&e->before_phase==4&&
       e->after_state==4&&!e->after_pc&&e->after_phase==3&&e->dispatched_scene==4&&
       explicit_back(b->flags)&&explicit_back(in->input_flags)&&e->after_history==0x40U&&
       b->stage==0&&a->stage==0&&b->joined==a->joined){
        if(e->from_pc||e->next_pc||e->filtered_event||e->before_current||
           e->after_current||(e->before_history&e->after_history))return T64V_ROM_ERR_PARAM;
        mask=0x40U;
    }
done:
    *out=mask;return 0;
}
