#include "t64v_board_selector2_m486.h"
#include "t64v_board_buffers_internal.h"
#include "t64v_board_epilogue_rom.h"
#include <stdlib.h>
#include <string.h>
int t64v_rom_board_selector2_m486(T64VRom *rom,
    T64VOriginalSetupStateM468 *setup,T64VOriginalUpdateHandlerEntry *entry,
    T64VBoardCreateSlotM472 *slot,const T64VBoardCreateLayoutM474 *layout,
    const T64VBoardNextWorkerM485 *worker,T64VBoardSelector2M486 *out)
{
    T64VBoardCreateSlotM472 *staged;
    T64VBoardSelector2M486 r={0};
    uint32_t event;
    unsigned i,j,count=0;
    int rc=0;
    if(!rom || !setup || !entry || !slot || !layout || !worker || !out)return -1;
    const T64VBoardBuffer regions[]={{rom,sizeof(*rom)},{setup,sizeof(*setup)},
      {entry,sizeof(*entry)},{slot,sizeof(*slot)},{layout,sizeof(*layout)},
      {worker,sizeof(*worker)},{out,sizeof(*out)},{rom->cache,rom->cache_size}};
    if(!t64v_board_buffers_disjoint(regions,sizeof(regions)/sizeof(regions[0])))return -1;
    if(!rom->file || !rom->fully_verified)return T64V_ROM_ERR_REVISION;
    if(worker->stop_pc!=0x80015150U || entry->source_stop_pc!=worker->stop_pc ||
       entry->parent.source_selected_pc!=worker->stop_pc ||
       entry->parent.source_after_jal_register_a0!=entry->parent.controller.source_return_v1 ||
       t64v_read_be16(setup->scene+28)!=2 || t64v_read_be16(setup->scene+30)!=2 ||
       slot->index!=4 || slot->stop_pc!=0x80012DB4U ||
       memcmp(setup->scene,entry->parent.source_scene_be64,64))return -1;
    for(i=0;i<4;i++){
        uint32_t a=entry->parent.source_player_addresses[i];
        if(!a || (a&3U) || a>UINT32_MAX-T64V_MARKED_ROWS_BOARD_BYTES ||
           t64v_read_be16(slot->boards[i]+0x312)!=(int16_t)i ||
           slot->boards[i][0x314]!=entry->parent.controller.player_status4[i] ||
           memcmp(slot->boards[i]+0x320,entry->parent.controller.player_words_be4[i],4))return -1;
        for(j=0;j<i;j++){
            uint32_t b=entry->parent.source_player_addresses[j];
            if(a<b+T64V_MARKED_ROWS_BOARD_BYTES && b<a+T64V_MARKED_ROWS_BOARD_BYTES)return -1;
        }
        if(slot->boards[i][0x314])count++;
    }
    if(!count || count!=slot->active_ordinal || (int)count!=t64v_read_be16(setup->scene+4))return -1;
    staged=malloc(sizeof(*staged));if(!staged)return -1;
    *staged=*slot;event=setup->event;
    for(i=0;i<4;i++){
        if(!staged->boards[i][0x314])continue;
        rc=t64v_rom_board_worker_epilogue(rom,staged->boards[i],&event,
            layout->descriptors[i][0x27],t64v_read_be16(layout->descriptors[i]+0x24));
        if(rc){free(staged);return rc;}
        r.active_calls++;
    }
    r.saved_flags=entry->parent.source_after_jal_register_a0;
    if(r.saved_flags&0x9000U){
        t64v_write_be16(setup->scene+70,0);
        t64v_write_be16(setup->scene+30,3);
        /* Include the original JAL delay-slot store of selector3;
         * stop at callee entry, before its body. */
        r.stop_pc=0x8001D588U;
    }else{
        t64v_write_be16(setup->scene+70,1);
        r.stop_pc=0x80015558U;
    }
    setup->event=event;memcpy(entry->parent.source_scene_be64,setup->scene,64);
    entry->source_stop_pc=r.stop_pc;*slot=*staged;free(staged);*out=r;return 0;
}
