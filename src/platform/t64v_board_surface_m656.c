#include "t64v_board_surface_m656.h"
#include "t64v_boot_menu_m602.h"
#include "t64v_game_draw_memory_m650.h"
#include "t64v_game_tail_draw_m659.h"
#include "../recovered/scene_common_icons_m660.h"
#include "../recovered/scene_common_border_m661.h"
#include "../../romloader/t64v_board_buffers_internal.h"
#include <stdlib.h>
#include <string.h>
#define ROOT_WORDS 65536U
#define FLAT_WORDS 262144U
#define RECT_CAP 16384U
struct T64VGameWorkspaceM667 {
    uint32_t root[ROOT_WORDS],flat[FLAT_WORDS];
    T64VRdpRectM651 *packets;
    size_t capacity;
    uint32_t growths,frames;
    T64VColdGraphicsIndexM668 index;
    /* Grid emission finishes before its command stream is expanded. */
    union {
        T64VGridDrawM634 grid;
        T64VCommandCacheM754 commands;
    } scratch;
    T64VRdpViewCacheM669 views;
#ifdef T64V_RASTER_WORK_M908
    T64VRasterWorkM908 raster_work;
#endif
#ifdef T64V_BACKDROP_REUSE_M905
    T64VBackdropReuseM905 *backdrop;
#endif
};
T64VGameWorkspaceM667 *t64v_game_workspace_create_m667(void)
{
    T64VGameWorkspaceM667 *w=malloc(sizeof(*w));
    if(w){
        w->packets=NULL;w->capacity=0;w->growths=0;w->frames=0;w->index.owner=NULL;
#ifdef T64V_BACKDROP_REUSE_M905
        w->backdrop=malloc(sizeof(*w->backdrop));
        if(w->backdrop){
            w->backdrop->valid=0;
            w->backdrop->hits=w->backdrop->misses=w->backdrop->bypasses=0;
        }
#endif
    }
    return w;
}
void t64v_game_workspace_destroy_m667(T64VGameWorkspaceM667 *w)
{
    if(w){
#ifdef T64V_BACKDROP_REUSE_M905
        free(w->backdrop);
#endif
        free(w->packets);free(w);
    }
}
int t64v_game_workspace_report_m667(const T64VGameWorkspaceM667 *w,T64VGameWorkspaceReportM667 *r)
{
    const T64VBoardBuffer rr[]={{w,sizeof(*w)},{r,sizeof(*r)}};
    if(!t64v_board_buffers_disjoint(rr,2))return -1;
    size_t bytes=sizeof(*w)+w->capacity*sizeof(*w->packets);
#ifdef T64V_BACKDROP_REUSE_M905
    if(w->backdrop)bytes+=sizeof(*w->backdrop);
#endif
    *r=(T64VGameWorkspaceReportM667){(uint32_t)bytes,
        (uint32_t)w->capacity,w->growths,w->frames};
    return 0;
}
#ifdef T64V_BACKDROP_REUSE_M905
int t64v_game_workspace_backdrop_m905(const T64VGameWorkspaceM667 *w,uint64_t stats[3])
{
    if(!w||!w->backdrop)return -1;
    const T64VBoardBuffer r[]={{w,sizeof(*w)},{w->backdrop,sizeof(*w->backdrop)},
        {w->packets,w->capacity*sizeof(*w->packets)},{stats,3*sizeof(*stats)}};
    if(!t64v_board_buffers_disjoint(r,4))return -1;
    stats[0]=w->backdrop->hits;stats[1]=w->backdrop->misses;stats[2]=w->backdrop->bypasses;
    return 0;
}
#endif
#ifdef T64V_SURFACE_PHASE_M906
#if defined(T64V_BACKDROP_REUSE_M905)
#error "M906 profiles the unchanged renderer; disable M905 experiment"
#endif
#define PHASE_ARGS ,T64VSurfaceClockM906 clock,T64VSurfaceTimingM906 *timing
#define PHASE_NONE ,NULL,NULL
#define STAMP(i) do {if(clock)stamps[i]=clock();}while(0)
#else
#define PHASE_ARGS
#define PHASE_NONE
#define STAMP(i) ((void)0)
#endif
#ifdef T64V_RASTER_WORK_M908
int t64v_game_workspace_raster_work_m908(const T64VGameWorkspaceM667 *w,T64VRasterWorkM908 *out)
{
    if(!w||!w->frames)return -1;
    const T64VBoardBuffer rr[]={{w,sizeof(*w)},{w->packets,w->capacity*sizeof(*w->packets)},{out,sizeof(*out)}};
    if(!t64v_board_buffers_disjoint(rr,3))return -1;
    *out=w->raster_work;return 0;
}
#endif
static int surface(T64VRom *rom,const T64VColdGraphicsM623 *g,const T64VBoardAssetsM649 *a,
    const uint8_t initial[32],uint32_t *scratch,uint32_t *pixels,size_t count,T64VBoardSurfaceReportM656 *out,int full,T64VGameWorkspaceM667 *w PHASE_ARGS)
{
    if(!rom||count<76800||!rom->fully_verified)return -1;
    const T64VBoardBuffer rr[]={{rom,sizeof(*rom)},{rom->cache,rom->cache_size},{g,sizeof(*g)},{a,sizeof(*a)},
        {initial,32},{scratch,76800U*4},{pixels,pixels?76800U*4:0},{out,sizeof(*out)},{w,w?sizeof(*w):0},{w?w->packets:NULL,w?w->capacity*sizeof(*w->packets):0}};
    if(!t64v_board_buffers_disjoint(rr,10))return -1;
#ifdef T64V_SURFACE_PHASE_M906
    if(!!clock!=!!timing)return -1;
    if(timing){
        for(unsigned i=0;i<10;i++){
            const T64VBoardBuffer pair[]={rr[i],{timing,sizeof(*timing)}};
            if(!t64v_board_buffers_disjoint(pair,2))return -1;
        }
    }
    uint64_t stamps[T64V_SURFACE_PHASES_M906+1];
    STAMP(0);
#endif
    uint32_t *root=w?w->root:malloc(ROOT_WORDS*4U),*flat=w?w->flat:malloc(FLAT_WORDS*4U);
    /* Allocate records according to actual flattened command count, not
       the theoretical worst case; the developer surface still has caps. */
    T64VRdpRectM651 *packets=NULL;
    T64VBoardSurfaceReportM656 r={0};T64VGameDrawMemoryM650 memory={rom,g};int rc=-1;
    if(!root||!flat)goto done;
    T64VIndexedGameMemoryM668 indexed={memory,w?&w->index:NULL};
    int (*read)(void *,uint32_t,void *,size_t)=t64v_game_draw_read_m650;
    void *ctx=&memory;
    if(w){
        if(w->index.owner!=g&&t64v_cold_graphics_index_m668(g,&w->index))goto done;
        read=t64v_game_draw_read_indexed_m668;ctx=&indexed;
    }
    STAMP(1);
#ifdef T64V_BACKDROP_REUSE_M905
    if(w&&w->backdrop){
        const T64VBoardBuffer cache_regions[]={{w->backdrop,sizeof(*w->backdrop)},
            {rom,sizeof(*rom)},{rom->cache,rom->cache_size},{g,sizeof(*g)},
            {a,sizeof(*a)},{initial,32},{scratch,76800U*4U},{pixels,pixels?76800U*4U:0},
            {out,sizeof(*out)},{w,sizeof(*w)},{w->packets,w->capacity*sizeof(*w->packets)}};
        if(!t64v_board_buffers_disjoint(cache_regions,11))goto done;
        rc=t64v_boot_background_cached_m905(&g->session.service,scratch,count,w->backdrop);
    }else
#endif
    rc=t64v_boot_background_m604(&g->session.service,scratch,count);
    if(rc)goto done;
    STAMP(2);
    rc=-1;
    if(w){
        if(t64v_board_stream_workspace_m669(rom,g,a,initial,0x80100000U,root,ROOT_WORDS,&r.stream,&w->scratch.grid))goto done;
    }else if(t64v_board_stream_scratch_m666(rom,g,a,initial,0x80100000U,root,ROOT_WORDS,&r.stream))goto done;
    size_t used=r.stream.word_count;
    if(full){
        T64VGameTailDrawM659 tail;T64VCommonIconsM660 icons;T64VCommonBorderM661 border;
        const uint8_t *scene=g->session.frame.setup.scene;
        if(t64v_game_tail_draw_m659(rom,g,a,r.stream.next_cursor,&tail)||
           t64v_common_icons_m660(scene,360,g->icons_data.table+1,tail.next_cursor,&icons)||
           t64v_common_border_m661(scene,360,icons.next_cursor,&border))goto done;
        if(used+tail.word_count+icons.word_count+border.word_count>ROOT_WORDS)goto done;
        memcpy(root+used,tail.words,tail.word_count*4U);used+=tail.word_count;
        memcpy(root+used,icons.words,icons.word_count*4U);used+=icons.word_count;
        memcpy(root+used,border.words,border.word_count*4U);used+=border.word_count;
    }
    STAMP(3);
    if(t64v_flatten_scratch_m754(root,used,read,ctx,flat,FLAT_WORDS,&r.flat,
        w?&w->scratch.commands:NULL))goto done;
    STAMP(4);
    size_t cap=0;
    for(size_t i=0;i<r.flat.words;i+=2)if(flat[i]>>24==0xe4U)cap++;
    if(cap>RECT_CAP)goto done;
    if(!cap)cap=1;
    if(w){
        if(cap>w->capacity){
            size_t grown=cap;
            if(w->capacity&&w->capacity*2U>grown)grown=w->capacity*2U;
            if(grown>RECT_CAP)grown=RECT_CAP;
            T64VRdpRectM651 *p=realloc(w->packets,grown*sizeof(*p));if(!p)goto done;
            w->packets=p;w->capacity=grown;w->growths++;
        }
        packets=w->packets;
    }else{packets=malloc(cap*sizeof(*packets));if(!packets)goto done;}
    if(t64v_rdp_packets_scratch_m666(flat,r.flat.words,packets,cap,&r.packets))goto done;
    STAMP(5);
    T64VRdpCacheReportM664 stats;
    if(w){
#ifdef T64V_RASTER_WORK_M908
        if(t64v_rdp_surface_profiled_m908(packets,r.packets.rectangles,read,ctx,scratch,count,&r.draw,&stats,&w->views,&w->raster_work))goto done;
#else
        if(t64v_rdp_surface_workspace_m669(packets,r.packets.rectangles,read,ctx,scratch,count,&r.draw,&stats,&w->views))goto done;
#endif
    }else if(full){
        if(t64v_rdp_surface_scratch_m666(packets,r.packets.rectangles,read,ctx,scratch,count,&r.draw,&stats))goto done;
    }else if(t64v_rdp_surface_m655(packets,r.packets.rectangles,read,ctx,scratch,count,&r.draw))goto done;
    STAMP(6);
    if (pixels) memcpy(pixels, scratch, 76800U*4);
    *out=r;rc=0;if(w)w->frames++;
#ifdef T64V_SURFACE_PHASE_M906
    if(timing){
        STAMP(T64V_SURFACE_PHASES_M906);
        T64VSurfaceTimingM906 t={0};
        t.valid=1;
        for(unsigned i=0;i<T64V_SURFACE_PHASES_M906;i++)
            if(stamps[i+1]<stamps[i])t.valid=0;
        if(t.valid){
            for(unsigned i=0;i<T64V_SURFACE_PHASES_M906;i++)
                t.phase[i]=stamps[i+1]-stamps[i];
            t.total=stamps[T64V_SURFACE_PHASES_M906]-stamps[0];
        }
        *timing=t;
    }
#endif
done:if(!w){free(packets);free(flat);free(root);}return rc;
}

int t64v_board_surface_m656(T64VRom *rom,const T64VColdGraphicsM623 *g,const T64VBoardAssetsM649 *a,
    const uint8_t initial[32],uint32_t *scratch,uint32_t *pixels,size_t count,T64VBoardSurfaceReportM656 *out)
{
    if (!pixels) return -1;
    return surface(rom,g,a,initial,scratch,pixels,count,out,0,NULL PHASE_NONE);
}
int t64v_game_surface_m662(T64VRom *rom,const T64VColdGraphicsM623 *g,const T64VBoardAssetsM649 *a,
    const uint8_t initial[32],uint32_t *scratch,uint32_t *pixels,size_t count,T64VBoardSurfaceReportM656 *out)
{
    if (!pixels) return -1;
    return surface(rom,g,a,initial,scratch,pixels,count,out,1,NULL PHASE_NONE);
}

int t64v_game_surface_workspace_m667(T64VRom *rom,const T64VColdGraphicsM623 *g,const T64VBoardAssetsM649 *a,
    const uint8_t initial[32],uint32_t *scratch,uint32_t *pixels,size_t count,T64VBoardSurfaceReportM656 *out,T64VGameWorkspaceM667 *w)
{
    if(!w||w->frames==UINT32_MAX)return -1;
    if (!pixels) return -1;
    return surface(rom,g,a,initial,scratch,pixels,count,out,1,w PHASE_NONE);
}

int t64v_game_surface_staged_m864(T64VRom *rom, const T64VColdGraphicsM623 *g,
    const T64VBoardAssetsM649 *a, const uint8_t initial[32], uint32_t *pixels, size_t count,
    T64VBoardSurfaceReportM656 *out, T64VGameWorkspaceM667 *w)
{
    if (!w || w->frames == UINT32_MAX) return -1;
    return surface(rom, g, a, initial, pixels, NULL, count, out, 1, w PHASE_NONE);
}

#ifdef T64V_SURFACE_PHASE_M906
int t64v_game_surface_profiled_m906(T64VRom *rom,const T64VColdGraphicsM623 *g,
    const T64VBoardAssetsM649 *a,const uint8_t initial[32],uint32_t *pixels,size_t count,
    T64VBoardSurfaceReportM656 *out,T64VGameWorkspaceM667 *w,
    T64VSurfaceClockM906 clock,T64VSurfaceTimingM906 *timing)
{
    if(!w||w->frames==UINT32_MAX||!clock||!timing)return -1;
    return surface(rom,g,a,initial,pixels,NULL,count,out,1,w,clock,timing);
}
#endif
