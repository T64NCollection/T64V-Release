#include "t64v_frame_profile_m677.h"
#include <string.h>
int t64v_frame_profile_init_m677(T64VFrameProfileM677 *p,uint64_t now)
{
    if(!p)return -1;
    memset(p,0,sizeof(*p));p->start_us=p->last_us=now;p->initialized=1;return 0;
}
int t64v_frame_profile_sample_m762(T64VFrameProfileM677 *p,uint64_t start,uint64_t update,
    uint64_t prepare,uint64_t end,const T64VPrepTimingM749 *timing,const uint64_t *before_swap)
{
    if(!p||p->initialized!=1||p->start_us>p->last_us||start<p->last_us||update<start||prepare<update||end<prepare||
        p->samples==UINT32_MAX||p->prep_samples>p->samples||p->output_samples>p->samples)return -1;
    if(timing&&(timing->surface_begin<update||timing->surface_end<timing->surface_begin||
        timing->wait_begin<timing->surface_end||timing->wait_end<timing->wait_begin||
        timing->wait_end>prepare))return -1;
    uint64_t duration[T64V_PROFILE_PHASES]={update-start,prepare-update,end-prepare};
    if(before_swap){
        uint64_t swap=*before_swap;
        if(swap<prepare||swap>end)return -1;
        duration[T64V_PROFILE_DRAW]=swap-prepare;
        duration[T64V_PROFILE_SWAP]=end-swap;
    }
    if(timing){
        duration[T64V_PROFILE_CPU_SURFACE]=timing->surface_end-timing->surface_begin;
        duration[T64V_PROFILE_TEXTURE_WAIT]=timing->wait_end-timing->wait_begin;
    }
    T64VFrameProfileM677 n=*p;
    for(unsigned i=0;i<T64V_PROFILE_PHASES;i++){
        if(duration[i]>UINT32_MAX||duration[i]>UINT64_MAX-n.sum[i])return -1;
        n.sum[i]+=duration[i];
        if(duration[i]>n.peak[i])n.peak[i]=(uint32_t)duration[i];
    }
    n.samples++;
    n.prep_samples+=timing!=NULL;
    n.output_samples+=before_swap!=NULL;
    n.last_us=end;
    if(end-n.start_us>=1000000U){
        if(n.windows==UINT32_MAX)return -1;
        for(unsigned i=0;i<T64V_PROFILE_PHASES;i++){
            uint32_t count=n.samples;
            if(i>=T64V_PROFILE_DRAW)count=n.output_samples;
            else if(i>=T64V_PROFILE_CPU_SURFACE)count=n.prep_samples;
            /* Quotient/remainder rounding avoids a sum+half overflow. */
            if(count){
                uint64_t a=n.sum[i]/count,r=n.sum[i]%count;
                if(a>UINT32_MAX||(a==UINT32_MAX&&2*r>=count))return -1;
                n.average[i]=(uint32_t)(a+(2*r>=count));
            }else n.average[i]=0;
            n.last_peak[i]=n.peak[i];n.sum[i]=0;n.peak[i]=0;
        }
        n.last_samples=n.samples;n.samples=0;
        n.last_prep_samples=n.prep_samples;n.prep_samples=0;
        n.last_output_samples=n.output_samples;n.output_samples=0;
        n.start_us=end;n.windows++;
        *p=n;return 1;
    }
    *p=n;return 0;
}

int t64v_frame_profile_sample_m749(T64VFrameProfileM677 *p,uint64_t start,uint64_t update,
    uint64_t prepare,uint64_t end,const T64VPrepTimingM749 *timing)
{
    return t64v_frame_profile_sample_m762(p,start,update,prepare,end,timing,NULL);
}

int t64v_frame_profile_sample_m677(T64VFrameProfileM677 *p,uint64_t start,uint64_t update,
    uint64_t prepare,uint64_t end)
{
    return t64v_frame_profile_sample_m762(p,start,update,prepare,end,NULL,NULL);
}
