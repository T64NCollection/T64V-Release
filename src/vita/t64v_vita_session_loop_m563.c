#include "t64v_vita_session_loop_m563.h"
#include "../../romloader/t64v_board_buffers_internal.h"
#include <psp2/kernel/processmgr.h>
#include <string.h>
int t64v_vita_session_loop_init_m563(T64VVitaSessionLoopM563 *loop,unsigned hz)
{
    if(!loop||!hz||hz>240)return -1;
    uint64_t now=sceKernelGetProcessTimeWide();
    if(t64v_vita_session_frame_init_m560(&loop->frame,hz,now))return -1;
    return t64v_telemetry_init(&loop->telemetry,now);
}
int t64v_vita_session_loop_m568(T64VVitaSessionLoopM563 *loop,
    T64VRom *rom,unsigned slot,T64VSessionInputClockM549 *input,
    const T64VSingleSessionM546 *s,const char *dir,const T64VMainModeGatesM565 *gates,
    const T64VSessionPresenterM568 *presenter,
    int first,int rows,int active,T64VSessionRectsM557 *scratch,
    T64VVitaSessionLoopReportM563 *out)
{
    if(!loop||!rom||!input||!s||!s->frame||!s->layout||!s->arena||!s->audio||
       !s->save||!scratch||!out)return -1;
    const T64VBoardBuffer regions[]={{loop,sizeof(*loop)},{rom,sizeof(*rom)},
        {rom->cache,rom->cache_size},{input,sizeof(*input)},{s,sizeof(*s)},
        {s->frame,sizeof(*s->frame)},{s->layout,sizeof(*s->layout)},
        {s->arena,sizeof(*s->arena)},{s->arena->bytes,s->arena->capacity},
        {s->audio,sizeof(*s->audio)},{s->save,sizeof(*s->save)},
        {dir,dir?strlen(dir)+1:0},{gates,gates?sizeof(*gates):0},{presenter,presenter?sizeof(*presenter):0},
        {presenter?presenter->context:NULL,presenter?presenter->context_bytes:0},{scratch,sizeof(*scratch)},{out,sizeof(*out)}};
    if(!t64v_board_buffers_disjoint(regions,sizeof(regions)/sizeof(regions[0])))return -1;
    T64VVitaSessionLoopReportM563 r={0};
    r.before_us=sceKernelGetProcessTimeWide();
    if(r.before_us<loop->telemetry.window_start_us)return -1;
    uint64_t old=loop->frame.presents;
    int rc=presenter?t64v_vita_session_frame_m568(&loop->frame,r.before_us,rom,slot,input,s,dir,gates,presenter,
        first,rows,active,scratch,&r.frame):gates?t64v_vita_session_frame_m565(&loop->frame,r.before_us,rom,slot,input,s,dir,gates,
        first,rows,active,scratch,&r.frame):
        t64v_vita_session_frame_m560(&loop->frame,r.before_us,rom,slot,input,s,dir,
        first,rows,active,scratch,&r.frame);
    if(rc<0)return rc;
    r.after_us=r.before_us;
    if(loop->frame.presents!=old){
        r.after_us=sceKernelGetProcessTimeWide();
        if(r.after_us<r.before_us)r.telemetry_status=-1;
        else r.telemetry_status=t64v_telemetry_present(&loop->telemetry,r.after_us,
            r.frame.schedule.simulation_ticks,
            r.frame.completed+(r.frame.update_status<0),r.frame.completed,
            r.frame.schedule.discarded_ticks);
    }
    *out=r;return rc;
}

int t64v_vita_session_loop_m563(T64VVitaSessionLoopM563 *loop,T64VRom *rom,
    unsigned slot,T64VSessionInputClockM549 *input,const T64VSingleSessionM546 *s,const char *dir,
    int first,int rows,int active,T64VSessionRectsM557 *scratch,T64VVitaSessionLoopReportM563 *out)
{
    return t64v_vita_session_loop_m565(loop,rom,slot,input,s,dir,NULL,first,rows,active,scratch,out);
}

int t64v_vita_session_loop_m565(T64VVitaSessionLoopM563 *loop,T64VRom *rom,
    unsigned slot,T64VSessionInputClockM549 *input,const T64VSingleSessionM546 *s,const char *dir,
    const T64VMainModeGatesM565 *gates,int first,int rows,int active,T64VSessionRectsM557 *scratch,
    T64VVitaSessionLoopReportM563 *out)
{
    return t64v_vita_session_loop_m568(loop,rom,slot,input,s,dir,gates,NULL,first,rows,active,scratch,out);
}
