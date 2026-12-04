#include "t64v_board_start_events_m481.h"
#include "t64v_board_buffers_internal.h"
#include <string.h>
static void voice(T64VBoardStartAudioM481 *a,unsigned i,unsigned channel)
{
    t64v_write_be32(a->records[i],a->gain_bits[channel]);
    t64v_write_be16(a->records[i]+4,0x7c00);
    if(a->records[i][6]!=3)a->records[i][6]=2;
}
static int request(T64VBoardStartAudioM481 *a,unsigned channel,int paired,int32_t *value)
{
    unsigned first,second,mod;
    *value=-1;
    if(a->disabled || channel>=15U)return 0;
    first=(unsigned)a->counters[channel]+a->bases[channel];
    if((int)first>=a->limit)return 0;
    if(first>=T64V_M481_AUDIO_RECORDS)return -1;
    mod=a->moduli[channel];
    if(!mod)return -1;
    a->counters[channel]=(uint8_t)(((unsigned)a->counters[channel]+1U)%mod);
    if(!paired){voice(a,first,channel);*value=a->ids[first];return 0;}
    second=(unsigned)a->counters[channel]+a->bases[channel];
    if((int)second>=a->limit)return 0; /* original preserves first counter step */
    if(second>=T64V_M481_AUDIO_RECORDS)return -1;
    a->counters[channel]=(uint8_t)(((unsigned)a->counters[channel]+1U)%mod);
    voice(a,first,channel);voice(a,second,channel);*value=a->ids[second];return 0;
}
static int mapping(T64VRom *rom,int16_t scene,int32_t *value)
{
    uint8_t b[4];uint32_t target;int rc;
    if(scene<3 || scene>11){*value=-1;return 0;}
    rc=t64v_rom_read(rom,0x4BD1CU+4U*(unsigned)(scene-3),b,4);
    if(rc)return rc;
    target=t64v_read_be32(b);
    switch(target){
    case 0x8001D674U:*value=6;break;
    case 0x8001D67CU:*value=5;break;
    case 0x8001D684U:*value=13;break;
    case 0x8001D688U:*value=-1;break;
    default:return T64V_ROM_ERR_REVISION;
    }
    return 0;
}
int t64v_rom_board_start_events_m481(T64VRom *rom,
    const T64VOriginalSetupStateM468 *setup,T64VOriginalUpdateHandlerEntry *entry,
    const T64VBoardStartTailM480 *tail,T64VBoardStartAudioM481 *audio,
    T64VBoardStartEventsM481 *out)
{
    T64VBoardStartAudioM481 a;T64VBoardStartEventsM481 r={0};
    uint32_t bits;unsigned i;int rc;
    if(!rom || !setup || !entry || !tail || !audio || !out)return -1;
    const T64VBoardBuffer regions[]={{rom,sizeof(*rom)},{setup,sizeof(*setup)},
        {entry,sizeof(*entry)},{tail,sizeof(*tail)},{audio,sizeof(*audio)},{out,sizeof(*out)},
        {rom->cache,rom->cache_size}};
    if(!t64v_board_buffers_disjoint(regions,sizeof(regions)/sizeof(regions[0])))return -1;
    if(!rom->file || !rom->fully_verified)return T64V_ROM_ERR_REVISION;
    bits=setup->event;
    if(bits&0x80000000U || tail->event_after!=bits || tail->event_a3!=bits ||
       tail->event_v1!=0 || tail->event_a0!=0x800DEB98U ||
       tail->stop_pc!=(bits?0x80020330U:0x80020384U) ||
       entry->source_stop_pc!=tail->stop_pc ||
       memcmp(setup->scene,entry->parent.source_scene_be64,64) ||
       (!audio->disabled && audio->limit>(int)T64V_M481_AUDIO_RECORDS))return -1;
    a=*audio;r.last_event_return=-1;
    for(i=0;bits;bits>>=1,++i){
        if(!(bits&1U))continue;
        if(request(&a,i,i==13U,&r.last_event_return))return -1;
        ++r.event_calls;if(i==13U)++r.paired_calls;
    }
    rc=mapping(rom,t64v_read_be16(setup->scene+18),&r.old_mapping);
    if(rc)return rc;
    rc=mapping(rom,t64v_read_be16(setup->scene+20),&r.new_mapping);
    if(rc)return rc;
    r.stop_pc=0x800203D4U;
    if(r.old_mapping!=r.new_mapping){
        if(r.old_mapping>=0)r.stop_pc=0x800203B8U;
        else if(r.new_mapping>=0)r.stop_pc=0x800203CCU;
    }
    *audio=a;*out=r;entry->source_stop_pc=r.stop_pc;return 0;
}
