#include "t64v_audio_resource_m490.h"
#include "t64v_board_buffers_internal.h"
#include "../src/recovered/scene4_original_mode_code.h"
#include <string.h>
int t64v_original_audio_resource_m490(
    T64VOriginalSetupStateM468 *setup,T64VOriginalUpdateHandlerEntry *entry,
    const T64VBoardConfirmM487 *confirm,const T64VAudioQueueReportM489 *queue,
    T64VBoardStartResourceM483 *audio,T64VAudioResourceM490 *live,
    T64VAudioResourceReportM490 *out)
{
    T64VBoardStartResourceM483 a;
    T64VAudioResourceM490 l;
    T64VAudioResourceReportM490 r={0};
    uint32_t sp,index,len;
    int16_t phase;
    if(!setup || !entry || !confirm || !queue || !audio || !live || !out)return -1;
    const T64VBoardBuffer regions[]={{setup,sizeof(*setup)},{entry,sizeof(*entry)},
       {confirm,sizeof(*confirm)},{queue,sizeof(*queue)},{audio,sizeof(*audio)},
       {live,sizeof(*live)},{out,sizeof(*out)}};
    if(!t64v_board_buffers_disjoint(regions,sizeof(regions)/sizeof(regions[0])))return -1;
    sp=entry->source_parent_sp_after_alloc;phase=t64v_read_be16(setup->scene+20);
    if(entry->source_stop_pc!=0x800258D0U || queue->stop_pc!=entry->source_stop_pc ||
       confirm->stop_pc!=0x8003278CU || confirm->mode_code<0 ||
       confirm->mode_code!=t64v_original_scene4_mode_code((uint16_t)t64v_read_be16(setup->scene+64),
            t64v_read_be16(setup->scene+38),phase) ||
       (phase!=5 && phase!=7 && phase!=9) ||
       entry->parent.source_selected_pc!=0x80015150U ||
       !(entry->parent.source_after_jal_register_a0&0x9000U) ||
       t64v_read_be16(setup->scene+28)!=2 || t64v_read_be16(setup->scene+30)!=3 ||
       t64v_read_be16(setup->scene+70)!=0 ||
       sp<112U || (sp&7U) || sp>UINT32_MAX-40U ||
       entry->source_handler_entry_sp!=sp+40U || queue->return_sp!=sp ||
       confirm->queue_sp!=sp-64U ||
       memcmp(setup->scene,entry->parent.source_scene_be64,64))return -1;
    a=*audio;l=*live;r.saved_code=(uint32_t)confirm->mode_code;
    if(l.disabled){
        /* Original immediate return and caller branch into common tail. */
        if(phase!=t64v_read_be16(setup->scene+24) && t64v_read_be16(setup->scene+4)>=2){
            t64v_write_be16(setup->scene+62,0);t64v_write_be16(setup->scene+64,0);
        }
        r.stop_pc=0x80015580U;r.branch=1;r.call_sp=sp;
    }else{
        if(a.phase==1U){
            if(a.object_address<0x80000000U || a.object_address>0x80800000U-52U ||
               (a.object_address&3U))return -1;
            if(t64v_read_be32(a.object+44)){
                if(a.selected_index>=14U)return -1;
                a.resource=a.table[a.selected_index];a.value=t64v_read_be16(a.object+50);
                a.countdown=16;a.phase=2;
            }
        }
        r.call_sp=sp-40U;
        if(a.phase==2U){
            /* Single-threaded snapshot of original phase check/recheck.
             * Publish waiting flag, do not consume a fictitious message. */
            l.wait_flag=1;r.stop_pc=0x80028740U;r.branch=2;
            r.call_a0=0x800DFD60U;r.call_a1=r.call_sp+36U;
            r.call_a2=1;r.call_ra=0x80025954U;
        }else{
            /* Source unsigned comparison against sign-extended LH. */
            if(l.table_address<0x80000000U || l.table_address>0x80800000U-116U ||
               (l.table_address&3U))return -1;
            index=r.saved_code<(uint32_t)(int32_t)l.count?r.saved_code:0;
            if(index>=14U)return -1;
            l.requested_index=index;a.selected_index=index;a.resource=a.table[index];
            len=l.entries[index][1];
            /* Bound unsupported wraparound before issuing a transfer request.
             * No actual read or DMA is done by this adapter. */
            if(len==UINT32_MAX)return -1;
            a.phase=4;r.stop_pc=0x8000E840U;r.branch=3;
            r.call_a0=l.entries[index][0];r.call_a1=l.destination;
            r.call_a2=len+(len&1U);r.call_ra=0x80025A00U;
        }
    }
    memcpy(entry->parent.source_scene_be64,setup->scene,64);
    entry->source_stop_pc=r.stop_pc;*audio=a;*live=l;*out=r;return 0;
}
