#include "t64v_board_start_ready_m484.h"
#include "t64v_board_buffers_internal.h"
#include "../src/recovered/scene_prepare_pattern.h"
#include <string.h>
int t64v_original_board_start_ready_m484(
    T64VOriginalSetupStateM468 *setup,
    const T64VOriginalSetupWorkerReportM469 *worker,
    T64VOriginalUpdateHandlerEntry *entry,T64VBoardCreateSlotM472 *slot,
    T64VBoardStartReadyM484 *out)
{
    T64VOriginalSetupStateM468 s;
    T64VOriginalUpdateHandlerEntry e;
    T64VBoardStartReadyM484 r;
    unsigned i,j;
    uint32_t addr;
    if(!setup || !worker || !entry || !slot || !out)return -1;
    const T64VBoardBuffer regions[]={{setup,sizeof(*setup)},{worker,sizeof(*worker)},
        {entry,sizeof(*entry)},{slot,sizeof(*slot)},{out,sizeof(*out)}};
    if(!t64v_board_buffers_disjoint(regions,sizeof(regions)/sizeof(regions[0])))return -1;
    if(entry->source_stop_pc!=0x800200E8U || slot->index || slot->active_ordinal ||
       slot->stop_pc!=0x80012AE4U || t64v_read_be16(setup->scene+30)!=0 ||
       !(t64v_read_be16(setup->scene+64)&15) ||
       (uint16_t)t64v_read_be16(setup->scene+64)>15U ||
       entry->parent.source_table_targets12[0]!=0x80015104U)return -1;
    s=*setup;e=*entry;r=*out;
    for(i=0;i<4U;i++){
        addr=e.parent.source_player_addresses[i];
        if(!addr || (addr&3U) || addr>UINT32_MAX-T64V_MARKED_ROWS_BOARD_BYTES ||
           t64v_read_be16(slot->boards[i]+0x312)!=(int16_t)i)return -1;
        for(j=0;j<i;j++){
            uint32_t b=e.parent.source_player_addresses[j];
            if(addr<b+T64V_MARKED_ROWS_BOARD_BYTES && b<addr+T64V_MARKED_ROWS_BOARD_BYTES)return -1;
        }
        e.parent.controller.player_status4[i]=slot->boards[i][0x314];
        memcpy(e.parent.controller.player_words_be4[i],slot->boards[i]+0x320,4);
    }
    if(t64v_read_be16(s.scene+20)==9)
        r.dispatch_token=(uint32_t)(int32_t)t64v_read_be16(s.scene+64);
    if(t64v_original_scene_prepare_pattern(s.prepare_control,s.prepare_masks,s.prepare_output) ||
       t64v_original_ready_update_m470(&s,worker,&e) ||
       e.source_stop_pc!=0x80015104U)return -1;
    r.prepare_calls=1;r.stop_pc=e.source_stop_pc;
    for(i=0;i<4U;i++)
        memcpy(slot->boards[i]+0x320,e.parent.controller.player_words_be4[i],4);
    *setup=s;*entry=e;*out=r;return 0;
}
