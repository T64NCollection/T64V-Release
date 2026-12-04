#include "t64v_vita_session_tick_m555.h"
#include "t64v_vita_session_pads_m553.h"
#include "../../romloader/t64v_board_buffers_internal.h"
#include <string.h>
int t64v_vita_session_tick_m565(T64VRom *rom,unsigned slot,
    T64VSessionInputClockM549 *clock,const T64VSingleSessionM546 *session,
    const char *save_directory,const T64VMainModeGatesM565 *gates,T64VVitaSessionTickM555 *out)
{
    if(!rom || !clock || !session || !out || slot>=4 || !session->frame ||
       !session->layout || !session->arena || !session->audio || !session->save)return -1;
    const T64VBoardBuffer regions[]={{rom,sizeof(*rom)},{rom->cache,rom->cache_size},
        {gates,gates?sizeof(*gates):0},{clock,sizeof(*clock)},{session,sizeof(*session)},{out,sizeof(*out)},
        {session->frame,sizeof(*session->frame)},{session->layout,sizeof(*session->layout)},
        {session->arena,sizeof(*session->arena)},{session->arena->bytes,session->arena->capacity},
        {session->audio,sizeof(*session->audio)},{session->save,sizeof(*session->save)},
        {save_directory,save_directory?strlen(save_directory)+1:0}};
    if(!t64v_board_buffers_disjoint(regions,sizeof(regions)/sizeof(regions[0])))return -1;
    T64VRawPad raw[4];T64VVitaSessionTickM555 r={0};
    if(t64v_vita_session_poll_local_m553(slot,raw))return -1;
    int rc=gates?t64v_session_raw_tick_m565(rom,raw,clock,session,gates,&r.tick):
        t64v_session_raw_tick_m551(rom,raw,clock,session,&r.tick);
    if(rc)return rc;
    r.view_status=t64v_session_view_m552(rom,session->frame,&r.view);
    if(session->save->operation_flag==2)
        r.save_status=!save_directory?2:
            t64v_session_save_store_m550(save_directory,session->save)==0?1:-1;
    *out=r;return 0;
}

int t64v_vita_session_tick_m555(T64VRom *rom,unsigned slot,
    T64VSessionInputClockM549 *clock,const T64VSingleSessionM546 *session,
    const char *dir,T64VVitaSessionTickM555 *out)
{
    return t64v_vita_session_tick_m565(rom,slot,clock,session,dir,NULL,out);
}
