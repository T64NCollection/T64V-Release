#include "t64v_cold_graphics_m623.h"
#include "../../romloader/t64v_board_buffers_internal.h"
#include "../recovered/marked_rows.h"
#include <stdlib.h>
#include <string.h>
typedef struct {uint32_t cursor,limit;} Arena;
static uint32_t alloc(Arena *a,uint32_t bytes,unsigned header)
{
    uint32_t base=(a->cursor+7U)&~7U,need=bytes+header;
    if(base>a->limit||need>a->limit-base)return 0;
    a->cursor=base+need;return base+header;
}
/* The last texture may need up to a full compressed stream beyond its
 * handle. Keep this startup-only cache bounded and fall back to ordinary
 * reads if the span cannot be staged. The session ROM cache stays in place. */
static int stage_textures(T64VRom *rom,const uint8_t addresses[4*T64V_BOOT_TABLE_COUNT_M617],
    T64VRom *staged)
{
    enum { MAX_STREAM=8+7348+(7348+7)/8, MAX_CACHE=512*1024 };
    uint32_t start=rom->length,end=0;
    for(unsigned i=0;i<T64V_BOOT_TABLE_COUNT_M617;i++){
        const uint32_t handle=t64v_read_be32(addresses+4*i);
        if(handle>=rom->length)return 0;
        if(handle<start)start=handle;
        if(handle>end)end=handle;
    }
    const uint32_t tail=rom->length-end;
    const uint32_t length=end-start+(tail<MAX_STREAM?tail:MAX_STREAM);
    if(length>MAX_CACHE)return 0;
    uint8_t *cache=malloc(length);
    if(!cache)return 0;
    if(t64v_rom_read_staged(rom,start,cache,length)){
        free(cache);
        return 0;
    }
    *staged=*rom;
    staged->cache=cache;
    staged->cache_start=start;
    staged->cache_size=length;
    staged->disk_reads=staged->cache_hits=0;
    return 1;
}

static int plan(T64VRom *texture_rom,const uint8_t addresses[4*T64V_BOOT_TABLE_COUNT_M617],
    const T64VColdGraphicsInputM623 *in,T64VColdGraphicsM623 *g,T64VColdPlanM613 *p,
    T64VBootTextureSourceM991 sources[T64V_BOOT_TABLE_COUNT_M617])
{
    Arena a={0x80270800U,0x80400000U};
#define RES(dst,bytes,header) do{(dst)=alloc(&a,(bytes),(header));if(!(dst))return -1;}while(0)
    RES(g->a.resource_guest[0],2414,8);
    for(unsigned i=1;i<5;i++)RES(g->a.resource_guest[i],6528,8);
    RES(g->a.resource_guest[5],3072,8);
    RES(g->a.copy_guest,3200,0);RES(g->a.command_guest,560,0);
    for(unsigned i=0;i<T64V_BOOT_TABLE_COUNT_M617;i++){
        T64VBootTextureSourceM991 *source=&sources[i];
        source->handle=t64v_read_be32(addresses+4*i);
        if(t64v_rom_read(texture_rom,source->handle,source->header,sizeof(source->header)))return -1;
        uint32_t size=t64v_read_be32(source->header)&0xffffffU;
        if(size<4||size>7348)return -1;
        RES(g->texture_guest[i],size-4,8);
    }
    RES(g->atlas.commands_guest,176,0);RES(g->atlas.strip_guest,9576,0);RES(g->atlas.linear_guest,9576,0);
    RES(g->b.command_guest,14160,0);
    for(unsigned i=0;i<5;i++)RES(g->b.source_guest[i],77312,8);
    RES(g->icons.command_guest,192,0);RES(g->icons.pixel_guest,864,0);RES(g->icons.retained_guest,11664,8);
    RES(g->overlay.command_guest,1720,0);
    const unsigned overlay_bytes[]={7196,5312,5312,5312,5312,2152};
    for(unsigned i=0;i<6;i++)RES(g->overlay.source_guest[i],overlay_bytes[i],8);
    for(unsigned i=0;i<3;i++){
        RES(g->tail.command_guest[i],i==2?1056:520,0);
        RES(g->tail.pixel_guest[i],i==2?27648:23040,0);
    }
    RES(g->c.pixels[0],20480,0);RES(g->c.commands[0],2240,0);
    RES(g->c.pixels[1],1280,0);RES(g->c.commands[1],560,0);
    RES(p->copy_base,T64V_ORIGINAL_RESOURCE_DST_BYTES,0);
    RES(p->command_base,T64V_ORIGINAL_RESOURCE_CMD_BYTES,0);
    RES(p->resource_payload,128,0);
    for(unsigned i=0;i<4;i++)RES(p->boot.node_address[i],4600,0);
    for(unsigned i=0;i<2;i++)RES(p->boot.workspace_address[i],T64V_ORIGINAL_WORKSPACE_ALLOC_BYTES,0);
    uint32_t stack;RES(stack,1136,0);p->worker_sp=stack+1024;
    RES(p->audio_object,84,0);RES(p->audio_nodes,32*in->audio_count,0);
    RES(p->scratch_guest,T64V_BOOT_IMAGE_BYTES_M592,0);
    g->scratch_guest=p->scratch_guest;g->guest_end=a.cursor;
    /* Reuse only between completed startup routines. All transient spans
     * within each individual constructor remain disjoint. */
    a.cursor=p->scratch_guest;a.limit=p->scratch_guest+T64V_BOOT_IMAGE_BYTES_M592;
    RES(g->a.resource_guest[6],4464,8);
    a.cursor=p->scratch_guest;RES(g->atlas.source_guest,13272,8);
    a.cursor=p->scratch_guest;RES(g->icons.source_guest[0],544,8);
    for(unsigned i=1;i<3;i++)RES(g->icons.source_guest[i],160,8);
    a.cursor=p->scratch_guest;
    for(unsigned i=0;i<3;i++)RES(g->tail.source_guest[i],i==2?28160:23040,8);
    a.cursor=p->scratch_guest;RES(g->c.source[0],32768,8);RES(g->c.source[1],1280,8);
#undef RES
    memcpy(g->tail.indexed_initial,in->indexed_initial,sizeof(g->tail.indexed_initial));
    p->boot.initial_worker=in->worker;p->boot.first_random=in->first_random;
    memcpy(p->boot.node_random,in->node_random,sizeof(in->node_random));
    memcpy(p->boot.workspace_initial,in->workspace_initial,sizeof(in->workspace_initial));
    p->prepare_control=in->prepare_control;p->audio_count=in->audio_count;p->layout=in->layout;
    return 0;
}
typedef struct {
    T64VRom *rom,*texture_rom;
    T64VColdGraphicsM623 *g;
    const T64VBootTextureSourceM991 *texture_sources;
} Hook;
static int init_hook(void *ctx,enum T64VOriginalInitHookType kind,T64VOriginalSceneInitHead *head,uint32_t a0,uint32_t a1)
{
    Hook *h=ctx;T64VColdGraphicsM623 *g=h->g;T64VRom *rom=h->rom;
    if(!head||kind<1||kind>4||g->hook_mask!=((1U<<(kind-1))-1U))return -1;
    int rc=0;
    if(kind==T64V_ORIGINAL_INIT_CONTEXT_A){
        rc=t64v_rom_boot_context_a_m615(rom,&g->a,&g->a_data);
        if(!rc)rc=t64v_rom_boot_tables_from_sources_m991(h->texture_rom,g->texture_guest,h->texture_sources,&g->textures);
        if(!rc)rc=t64v_rom_boot_atlas_m617(rom,&g->atlas,&g->atlas_data);
    }else if(kind==T64V_ORIGINAL_INIT_CONTEXT_B){
        rc=t64v_rom_boot_context_b_m619(rom,&g->b,&g->b_data);
        if(!rc)rc=t64v_rom_boot_icons_m620(rom,&g->icons,&g->icons_data);
        if(!rc)rc=t64v_rom_boot_overlay_m621(rom,&g->overlay,&g->overlay_data);
        if(!rc)rc=t64v_rom_boot_context_tail_m622(rom,&g->tail,&g->tail_data);
    }else if(kind==T64V_ORIGINAL_INIT_CONTEXT_C)
        rc=t64v_rom_boot_context_c_m618(rom,&g->c,&g->c_data);
    else if(a0!=0x80270800U||a1!=5632U)rc=-1;
    if(!rc)g->hook_mask|=1U<<(kind-1);
    return rc;
}
int t64v_cold_graphics_init_m623(T64VRom *rom,const T64VColdGraphicsInputM623 *in,const char *dir,T64VColdGraphicsM623 *out)
{
    if(!rom||!in||!rom->fully_verified||in->audio_count<1||in->audio_count>T64V_M489_NODES)return -1;
    const T64VBoardBuffer r[]={{rom,sizeof(*rom)},{rom->cache,rom->cache_size},{in,sizeof(*in)},
        {dir,dir?strlen(dir)+1:0},{in->workspace_initial[0],T64V_ORIGINAL_WORKSPACE_ALLOC_BYTES},
        {in->workspace_initial[1],T64V_ORIGINAL_WORKSPACE_ALLOC_BYTES},{in->indexed_initial,27648},{out,sizeof(*out)}};
    if(!t64v_board_buffers_disjoint(r,8))return -1;
    uint8_t addresses[4*T64V_BOOT_TABLE_COUNT_M617];
    if(t64v_rom_read(rom,0x80041facU-0x7ffff400U,addresses,sizeof(addresses)))return -1;
    T64VColdGraphicsM623 *n=calloc(1,sizeof(*n));if(!n)return T64V_ROM_ERR_MEMORY;
    T64VRom staged;
    T64VRom *texture_rom=stage_textures(rom,addresses,&staged)?&staged:rom;
    T64VBootTextureSourceM991 texture_sources[T64V_BOOT_TABLE_COUNT_M617];
    T64VColdPlanM613 p={0};
    int rc=plan(texture_rom,addresses,in,n,&p,texture_sources);
    Hook h={rom,texture_rom,n,texture_sources};
    if(!rc)rc=t64v_cold_init_m613(rom,&p,dir,init_hook,&h,&n->session);
    if(texture_rom==&staged){
        rom->disk_reads+=staged.disk_reads;
        rom->cache_hits+=staged.cache_hits;
        free(staged.cache);
    }
    if(!rc&&n->hook_mask!=15U)rc=-1;
    if(!rc)*out=*n;
    free(n);return rc;
}
