#include "scene_flatten_dl_m650.h"
#include "marked_rows.h"
#include "../../romloader/t64v_board_buffers_internal.h"
#include <stdlib.h>
#include <string.h>
#define DEPTH 16U
#define BUDGET 1000000U
typedef struct {
    int (*read)(void *,uint32_t,void *,size_t);
    void *ctx;uint32_t *out;size_t cap;
    uint32_t path[DEPTH],budget;
    T64VCommandCacheM754 *cache;
    T64VFlatReportM650 r;
} Walk;
static int command(Walk *,uint32_t,uint32_t,unsigned);
static int read_pair(Walk *w, uint32_t addr, uint32_t *op, uint32_t *arg)
{
    T64VCommandCacheM754 *cache = w->cache;
    unsigned slot = (addr >> 3) % T64V_COMMAND_CACHE_SIZE_M754;
    if (cache && cache->addresses[slot] == addr) {
        *op = cache->pairs[slot][0];
        *arg = cache->pairs[slot][1];
        return 0;
    }
    uint8_t bytes[8];
    if (w->read(w->ctx, addr, bytes, sizeof(bytes))) return -1;
    *op = t64v_read_be32(bytes);
    *arg = t64v_read_be32(bytes + 4);
    if (cache) {
        cache->pairs[slot][0] = *op;
        cache->pairs[slot][1] = *arg;
        cache->addresses[slot] = addr;
    }
    return 0;
}
static int list(Walk *w,uint32_t addr,unsigned depth)
{
    if(depth>DEPTH||(addr&3U)||addr<0x80000000U||addr>=0x80400000U)return -1;
    for(unsigned i=0;i+1<depth;i++)if(w->path[i]==addr)return -1;
    w->path[depth-1]=addr;w->r.lists++;
    if(w->r.max_depth<depth)w->r.max_depth=depth;
    for(;;){
        uint32_t op,arg;
        if(!w->budget||addr>0x80400000U-8U||read_pair(w,addr,&op,&arg))return -1;
        if(op==0xb8000000U){w->budget--;return arg?-1:0;}
        if(op==0x06010000U){w->budget--;return list(w,arg,depth+1);}
        if(command(w,op,arg,depth))return -1;
        addr+=8;
    }
}
static int command(Walk *w,uint32_t op,uint32_t arg,unsigned depth)
{
    if(!w->budget)return -1;
    w->budget--;
    if(op==0x06000000U)return list(w,arg,depth+1);
    /* Refuse other control-flow commands; no silent skipped branches. */
    if((op>>24)==6U||(op>>24)==0xb8U||w->cap-w->r.words<2)return -1;
    w->out[w->r.words++]=op;w->out[w->r.words++]=arg;return 0;
}
static int flatten(const uint32_t *in,size_t count,int (*read)(void *,uint32_t,void *,size_t),
    void *ctx,uint32_t *out,size_t capacity,T64VFlatReportM650 *report,int disposable,T64VCommandCacheM754 *cache)
{
    if(!read||count%2||capacity<2||count>BUDGET*2U||capacity>BUDGET*2U)return -1;
    const T64VBoardBuffer r[]={{in,count*4U},{out,capacity*4U},{report,sizeof(*report)},
        {cache,cache?sizeof(*cache):0}};
    if(!t64v_board_buffers_disjoint(r,4))return -1;
    /* Guest command addresses are nonzero. Only populated slots need pairs. */
    if(cache)memset(cache->addresses,0,sizeof(cache->addresses));
    Walk w={.read=read,.ctx=ctx,.cap=capacity,.budget=BUDGET,.cache=cache};
    w.out=disposable?out:malloc(capacity*4U);if(!w.out)return -1;
    int rc=-1;
    for(size_t i=0;i<count;i+=2)if(command(&w,in[i],in[i+1],0))goto done;
    if(!disposable)memcpy(out,w.out,w.r.words*4U);
    *report=w.r;rc=0;
done:if(!disposable)free(w.out);return rc;
}

int t64v_flatten_dl_m650(const uint32_t *in,size_t count,int (*read)(void *,uint32_t,void *,size_t),
    void *ctx,uint32_t *out,size_t capacity,T64VFlatReportM650 *report)
{
    return flatten(in,count,read,ctx,out,capacity,report,0,NULL);
}
int t64v_flatten_scratch_m666(const uint32_t *in,size_t count,int (*read)(void *,uint32_t,void *,size_t),
    void *ctx,uint32_t *out,size_t capacity,T64VFlatReportM650 *report)
{
    return flatten(in,count,read,ctx,out,capacity,report,1,NULL);
}

int t64v_flatten_scratch_m754(const uint32_t *in,size_t count,int (*read)(void *,uint32_t,void *,size_t),
    void *ctx,uint32_t *out,size_t capacity,T64VFlatReportM650 *report,T64VCommandCacheM754 *cache)
{
    return flatten(in,count,read,ctx,out,capacity,report,1,cache);
}
