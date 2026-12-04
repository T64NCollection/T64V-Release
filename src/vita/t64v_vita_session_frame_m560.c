#include "t64v_vita_session_frame_m560.h"
#include "../../romloader/t64v_board_buffers_internal.h"
#include <string.h>
#include <vita2d.h>
int t64v_vita_session_frame_init_m560(T64VVitaSessionFrameM560 *d,
    unsigned hz,uint64_t now)
{
    T64VClock clock;
    if(!d||t64v_clock_init(&clock,hz,now))return -1;
    memset(d,0,sizeof(*d));d->clock=clock;return 0;
}
int t64v_vita_session_frame_m568(T64VVitaSessionFrameM560 *d,
    uint64_t now,T64VRom *rom,unsigned slot,T64VSessionInputClockM549 *input,
    const T64VSingleSessionM546 *s,const char *dir,const T64VMainModeGatesM565 *gates,
    const T64VSessionPresenterM568 *presenter,
    int first,int rows,int active,T64VSessionRectsM557 *scratch,
    T64VVitaSessionFrameReportM560 *report)
{
    if(!d||!rom||!input||!s||!s->frame||!s->layout||!s->arena||!s->audio||!s->save||
       !scratch||!report||slot>=4||first<0||first>=32||rows<1||rows>32-first||
       (active!=0&&active!=1)||
       (presenter&&(!presenter->prepare||!presenter->draw||!presenter->context||!presenter->context_bytes)))return -1;
    const T64VBoardBuffer regions[]={{d,sizeof(*d)},{rom,sizeof(*rom)},
        {rom->cache,rom->cache_size},{input,sizeof(*input)},{s,sizeof(*s)},
        {s->frame,sizeof(*s->frame)},{s->layout,sizeof(*s->layout)},
        {s->arena,sizeof(*s->arena)},{s->arena->bytes,s->arena->capacity},
        {s->audio,sizeof(*s->audio)},{s->save,sizeof(*s->save)},
        {dir,dir?strlen(dir)+1:0},{gates,gates?sizeof(*gates):0},{presenter,presenter?sizeof(*presenter):0},
        {presenter?presenter->context:NULL,presenter?presenter->context_bytes:0},{scratch,sizeof(*scratch)},{report,sizeof(*report)}};
    if(!t64v_board_buffers_disjoint(regions,sizeof(regions)/sizeof(regions[0]))||
       !d->clock.simulation_hz||d->clock.simulation_hz>240||
       d->clock.debt_units>=1000000||now<d->clock.previous_us)return -1;
    T64VVitaSessionFrameReportM560 r={0};
    if(d->terminal_status){r.update_status=d->terminal_status;r.draw_status=1;*report=r;return 1;}
    r.schedule=t64v_clock_advance(&d->clock,now);
    for(unsigned i=0;i<r.schedule.simulation_ticks;i++){
        int rc=gates?t64v_vita_session_tick_m565(rom,slot,input,s,dir,gates,&d->latest):
            t64v_vita_session_tick_m555(rom,slot,input,s,dir,&d->latest);
        if(rc){d->terminal_status=rc;d->has_snapshot=0;r.update_status=rc;break;}
        d->has_snapshot=1;d->completed_updates++;r.completed++;
        /* M547 deliberately ends at the actual main mode selector. Do not
         * attempt a second update there even during catch-up. */
        if(!gates&&d->latest.tick.next_pc==0x8001FA70U){
            d->terminal_status=T64V_FRAME_MAIN_MODE_BOUNDARY_M560;
            r.update_status=d->terminal_status;d->has_snapshot=0;break;
        }
    }
    int nonboard=1;
    if(!r.update_status&&presenter&&(!d->has_snapshot||d->latest.view_status))
        nonboard=presenter->prepare(presenter->context,s->frame);
    vita2d_start_drawing();vita2d_clear_screen();
    if(nonboard<0)r.draw_status=-1;
    else if(!nonboard)r.draw_status=presenter->draw(presenter->context);
    else r.draw_status=d->has_snapshot?
        t64v_vita_session_gxm_m559(&d->latest,first,rows,active,scratch):1;
    vita2d_end_drawing();vita2d_swap_buffers();d->presents++;
    *report=r;return r.update_status?1:0;
}

int t64v_vita_session_frame_m560(T64VVitaSessionFrameM560 *d,uint64_t now,
    T64VRom *rom,unsigned slot,T64VSessionInputClockM549 *input,
    const T64VSingleSessionM546 *s,const char *dir,
    int first,int rows,int active,T64VSessionRectsM557 *scratch,T64VVitaSessionFrameReportM560 *report)
{
    return t64v_vita_session_frame_m565(d,now,rom,slot,input,s,dir,NULL,first,rows,active,scratch,report);
}

int t64v_vita_session_frame_m565(T64VVitaSessionFrameM560 *d,uint64_t now,
    T64VRom *rom,unsigned slot,T64VSessionInputClockM549 *input,
    const T64VSingleSessionM546 *s,const char *dir,const T64VMainModeGatesM565 *gates,
    int first,int rows,int active,T64VSessionRectsM557 *scratch,T64VVitaSessionFrameReportM560 *report)
{
    return t64v_vita_session_frame_m568(d,now,rom,slot,input,s,dir,gates,NULL,first,rows,active,scratch,report);
}
