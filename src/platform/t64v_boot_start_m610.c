#include "t64v_boot_start_m610.h"
#include "../../romloader/t64v_session_feed_m551_internal.h"
#include "../../romloader/t64v_board_buffers_internal.h"
#include <string.h>
typedef struct {T64VSessionInputClockM549 clock;T64VRawPad raw[4];} Poll;
static int sample(void *ctx,const uint8_t current[64],uint8_t next[64])
{
    Poll *p=ctx;
    return t64v_session_input_m549(&p->clock,current,p->raw,next);
}
int t64v_boot_start_m610(T64VRom *rom,const T64VBoardCreateLayoutM474 *layout,
    T64VMultiFrameM505 *f,T64VRoundAudioM510 *a,T64VSessionInputClockM549 *clock,
    const T64VRawPad raw[4],T64VRoundConfirmM510 *out)
{
    if(!rom)return -1;
    const T64VBoardBuffer r[]={{rom,sizeof(*rom)},{rom->cache,rom->cache_size},
        {layout,sizeof(*layout)},{f,sizeof(*f)},{a,sizeof(*a)},{clock,sizeof(*clock)},
        {raw,4*sizeof(*raw)},{out,sizeof(*out)}};
    if(!t64v_board_buffers_disjoint(r,8)||clock->initialized>1||
       f->worker.stop_pc!=0x80015150U||f->entry.source_stop_pc!=0x80015150U)return -1;
    Poll p={.clock=*clock};memcpy(p.raw,raw,sizeof(p.raw));
    T64VPadFeedM551 feed={.poll=sample,.context=&p};
    uint8_t placeholder[64]={0};
    int rc=t64v_rom_round_start_feed_m551(rom,layout,placeholder,f,a,out,&feed);
    if(!rc)*clock=p.clock;
    return rc;
}
