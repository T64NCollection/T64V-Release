#include "t64v_session_raw_m551.h"
#include "../../romloader/t64v_session_feed_m551_internal.h"
#include "../../romloader/t64v_board_buffers_internal.h"
typedef struct {
    T64VSessionInputClockM549 clock;
    T64VRawPad raw[4];
} Poll;
static int sample(void *ctx,const uint8_t current[64],uint8_t next[64])
{
    Poll *p=ctx;
    return t64v_session_input_m549(&p->clock,current,p->raw,next);
}
int t64v_session_raw_tick_m565(T64VRom *rom,
    const T64VRawPad raw[4],T64VSessionInputClockM549 *clock,
    const T64VSingleSessionM546 *session,const T64VMainModeGatesM565 *gates,T64VSingleTickM546 *out)
{
    if(!rom || !raw || !clock || !session || !out || !session->frame ||
       !session->layout || !session->arena || !session->audio || !session->save)return -1;
    const T64VBoardBuffer regions[]={{rom,sizeof(*rom)},{rom->cache,rom->cache_size},
        {gates,gates?sizeof(*gates):0},{raw,4*sizeof(*raw)},{clock,sizeof(*clock)},{session,sizeof(*session)},
        {out,sizeof(*out)},{session->frame,sizeof(*session->frame)},
        {session->layout,sizeof(*session->layout)},{session->arena,sizeof(*session->arena)},
        {session->arena->bytes,session->arena->capacity},
        {session->audio,sizeof(*session->audio)},{session->save,sizeof(*session->save)}};
    if(!t64v_board_buffers_disjoint(regions,sizeof(regions)/sizeof(regions[0])) ||
       clock->initialized>1)return -1;
    Poll p={.clock=*clock};memcpy(p.raw,raw,sizeof(p.raw));
    T64VPadFeedM551 feed={.poll=sample,.context=&p};
    uint8_t placeholder[64]={0};
    int rc=t64v_rom_session_feed_m565(rom,placeholder,session,gates,out,&feed);
    /* Every successful path includes exactly one feed; the internal
     * provider rejects multiple calls before any later publication. */
    if(!rc)*clock=p.clock;
    return rc;
}

int t64v_session_raw_tick_m551(T64VRom *rom,const T64VRawPad raw[4],
    T64VSessionInputClockM549 *clock,const T64VSingleSessionM546 *session,T64VSingleTickM546 *out)
{
    return t64v_session_raw_tick_m565(rom,raw,clock,session,NULL,out);
}
