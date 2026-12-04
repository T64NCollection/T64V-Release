#include "t64v_board_confirm_m487.h"
#include "t64v_board_buffers_internal.h"
#include "../src/recovered/scene4_original_mode_code.h"
#include <string.h>
int t64v_original_board_confirm_m487(
    T64VOriginalSetupStateM468 *setup,T64VOriginalUpdateHandlerEntry *entry,
    const T64VBoardSelector2M486 *sweep,T64VBoardStartResourceM483 *audio,
    T64VBoardConfirmM487 *out)
{
    T64VBoardConfirmM487 r={0};
    uint32_t sp;
    int16_t active;
    if(!setup || !entry || !sweep || !audio || !out)return -1;
    const T64VBoardBuffer regions[]={{setup,sizeof(*setup)},{entry,sizeof(*entry)},
        {sweep,sizeof(*sweep)},{audio,sizeof(*audio)},{out,sizeof(*out)}};
    if(!t64v_board_buffers_disjoint(regions,sizeof(regions)/sizeof(regions[0])))return -1;
    active=t64v_read_be16(setup->scene+20);
    if((active!=5 && active!=7 && active!=9) ||
       entry->parent.source_selected_pc!=0x80015150U ||
       entry->source_stop_pc!=sweep->stop_pc ||
       sweep->saved_flags!=entry->parent.source_after_jal_register_a0 ||
       sweep->active_calls<1 || sweep->active_calls>4 ||
       t64v_read_be16(setup->scene+4)!=(int)sweep->active_calls ||
       t64v_read_be16(setup->scene+28)!=2 ||
       memcmp(setup->scene,entry->parent.source_scene_be64,64))return -1;
    sp=entry->source_parent_sp_after_alloc;
    if(sp<64 || (sp&7U) || sp>UINT32_MAX-40U ||
       entry->source_handler_entry_sp!=sp+40U)return -1;
    r.mode_code=-1;
    if(sweep->saved_flags&0x9000U){
        if(sweep->stop_pc!=0x8001D588U || t64v_read_be16(setup->scene+30)!=3 ||
           t64v_read_be16(setup->scene+70)!=0 || audio->selected_index>=14 ||
           audio->object_address<0x80000000U || audio->object_address>0x80800000U-84U ||
           (audio->object_address&3U))return -1;
        r.mode_code=t64v_original_scene4_mode_code((uint16_t)t64v_read_be16(setup->scene+64),
            t64v_read_be16(setup->scene+38),active);
        /* Original F12=1.0; signed halfword is exactly representable
         * as single precision, multiply and truncation are exact. */
        audio->resource=audio->table[audio->selected_index];
        r.message_type=10;r.message_value=audio->resource;
        r.queue_a0=audio->object_address+72U;
        r.queue_sp=sp-24U-40U;r.queue_a1=r.queue_sp+24U;
        r.queue_a2=0;r.queue_ra=0x8002B2FCU;
        r.stop_pc=0x8003278CU;
    }else{
        if(sweep->stop_pc!=0x80015558U || t64v_read_be16(setup->scene+30)!=2 ||
           t64v_read_be16(setup->scene+70)!=1)return -1;
        if(active!=t64v_read_be16(setup->scene+24) && t64v_read_be16(setup->scene+4)>=2){
            t64v_write_be16(setup->scene+64,0);t64v_write_be16(setup->scene+62,0);
        }
        r.stop_pc=0x80015580U;
    }
    memcpy(entry->parent.source_scene_be64,setup->scene,64);
    entry->source_stop_pc=r.stop_pc;*out=r;return 0;
}
