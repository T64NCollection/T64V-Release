#include "t64v_boot_tail_m588.h"
#include "t64v_board_buffers_internal.h"
#include "../src/recovered/marked_rows.h"
static int map(T64VRom *rom,int16_t phase,int *out)
{
    if(phase<0||phase>17)return -1;
    *out=-1;
    if(phase>=3&&phase<=11){
        uint8_t b[4];
        int rc=t64v_rom_read(rom,0x4bd1cU+4U*(unsigned)(phase-3),b,sizeof(b));
        if(rc)return rc;
        uint32_t target=t64v_read_be32(b);
        switch(target){
        case 0x8001d674U:*out=6;break;
        case 0x8001d67cU:*out=5;break;
        case 0x8001d684U:*out=13;break;
        case 0x8001d688U:break;
        default:return T64V_ROM_ERR_REVISION;
        }
    }
    return 0;
}
static int tail(T64VRom *rom,T64VBootWorkerM580 *w,uint32_t history,int allow_mode)
{
    if(!rom||!rom->file||!rom->fully_verified||!w)return -1;
    const T64VBoardBuffer r[]={{rom,sizeof(*rom)},{rom->cache,rom->cache_size},{w,sizeof(*w)}};
    if(!t64v_board_buffers_disjoint(r,3))return -1;
    int previous=t64v_read_be16(w->scene+18),phase=t64v_read_be16(w->scene+20);
    if(previous>allow_mode||phase>allow_mode||
       (previous>4&&previous<12&&(previous&1))||(phase>4&&phase<12&&(phase&1)))return -1;
    uint32_t event=w->scene_event&~history;
    if(event&0x80000000U)return -1; /* original signed shift would never terminate */
    int old,next;
    int rc=map(rom,(int16_t)t64v_read_be16(w->scene+18),&old);
    if(rc)return rc;
    rc=map(rom,(int16_t)t64v_read_be16(w->scene+20),&next);
    if(rc)return rc;
    if(old>=0&&old!=next&&allow_mode==3)return -1; /* no unsupported audio stop */
    if(t64v_read_be16(w->scene+20)!=t64v_read_be16(w->scene+22))w->scene[328]=0;
    t64v_write_be16(w->scene+8,(uint16_t)(t64v_read_be16(w->scene+8)-1U));
    w->scene_event=event;
    /* With original audio-disabled global nonzero, event requests
     * 25AFC/25C14 and first mapping start 258D0 return without audio
     * RAM changes. Source phase11 restoration is outside this domain. */
    return 0;
}

int t64v_boot_tail_m588(T64VRom *rom,T64VBootWorkerM580 *w,uint32_t history)
{
    return tail(rom,w,history,3);
}
/* Original audio engine status at 800482E4 is explicitly zero
 * (not merely disabled 800482C4), so stop leaf also returns unchanged. */
int t64v_boot_tail_silent_m601(T64VRom *rom,T64VBootWorkerM580 *w,uint32_t history)
{
    return tail(rom,w,history,4);
}

int t64v_boot_tail_silent_m603(T64VRom *rom,T64VBootWorkerM580 *w,uint32_t history)
{
    return tail(rom,w,history,17);
}
