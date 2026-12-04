#include "t64v_board_active_normal_internal.h"
#include "t64v_piece_step_m494.h"
#include "t64v_piece_step_internal.h"
#include "t64v_drop_tables.h"
#include "../src/recovered/drop_timing.h"
#include "t64v_board_buffers_internal.h"
#include "t64v_rotation_step_bridge.h"
#include "t64v_lateral_bridge.h"
#include "t64v_original_board_step.h"
#include "../src/recovered/board_step_dispatch.h"
#include "../src/recovered/offset_smoothing.h"
#include <string.h>
typedef struct {T64VRom *rom;uint32_t event;} Context;
#define H(o) t64v_read_be16(b+(o))
#define W(o,v) t64v_write_be16(b+(o),(v))
static int invoke(void *opaque,int helper,int32_t arg,uint8_t *b)
{
    Context *c=opaque;int rc;
    if(helper==T64V_STEP_ROTATION){
        T64VOriginalRotationFrame f={0};
        f.step=(T64VRotationStepState){H(0x324),(uint16_t)H(0x322),b[0x2cb],b[0x2c8],
          H(0x350),H(0x352),H(0x354),H(0x358),H(0x35a),H(0x362),H(0x364),c->event};
        f.group=H(0x348);f.variant=H(0x34c);f.shape_size_flag=H(0x34a);
        f.board_width=H(0x374);f.board_height=H(0x376);f.alternate_tables=b[0x2c4];
        f.allow_kicks=b[0x2c9];f.special_height=b[0x2c5];f.occupied=b+0x378;
        rc=t64v_rotation_step_from_rom(c->rom,&f,arg);if(rc)return rc;
        W(0x350,f.step.logical_selector);W(0x352,f.step.display_selector);W(0x354,f.step.pending_offset);
        W(0x358,f.step.piece_x);W(0x35a,f.step.piece_y);W(0x362,f.step.phase_1);W(0x364,f.step.phase_2);
        c->event=f.step.global_event_bits;
    }else if(helper==T64V_STEP_LATERAL){
        T64VOriginalLateralStep f={0};
        f.move=(T64VHorizontalMoveState){H(0x324),(uint16_t)H(0x320),H(0x350),H(0x358),H(0x356),
            H(0x35c),H(0x362),H(0x364),c->event};
        f.shape_group=H(0x348);f.shape_variant=H(0x34c);f.shape_size_flag=H(0x34a);
        f.piece_y=H(0x35a);f.board_width=H(0x374);f.board_height=H(0x376);
        f.alternate_tables=b[0x2c4];f.occupied=b+0x378;
        rc=t64v_lateral_step_from_rom(c->rom,&f);if(rc)return rc;
        W(0x358,f.move.piece_x);W(0x356,f.move.last_direction);W(0x35c,f.move.repeat_countdown);
        W(0x362,f.move.rotation_wait_1);W(0x364,f.move.rotation_wait_2);c->event=f.move.global_event_bits;
    }else if(helper==T64V_STEP_GRAVITY){
        T64VOriginalBoardStep f={0};
        f.gravity=(T64VGravityState){H(0x324),(uint16_t)H(0x320),H(0x35e),H(0x326),H(0x35a),H(0x350),H(0x360),H(0x31a)};
        f.shape_group=H(0x348);f.shape_variant=H(0x34c);f.shape_size_flag=H(0x34a);f.piece_x=H(0x358);
        f.board_width=H(0x374);f.board_height=H(0x376);f.alternate_tables=b[0x2c4];f.occupied=b+0x378;
        rc=t64v_original_board_step(c->rom,&f);if(rc)return rc;
        W(0x35e,f.gravity.step_remaining);W(0x35a,f.gravity.piece_y);W(0x360,f.gravity.lock_remaining);W(0x31a,f.gravity.lock_state);
    }else if(helper==T64V_STEP_SMOOTH){
        int16_t delta=H(0x354),pos=H(0x352);
        t64v_offset_smooth(&delta,&pos);W(0x354,delta);W(0x352,pos);
    }else if(helper==T64V_STEP_INTERVAL){
        T64VDropTables tables;
        rc=t64v_drop_tables_load(c->rom,&tables);if(rc)return rc;
        W(0x326,(int16_t)t64v_drop_interval_for_mode(H(0x2e8),H(0x32e),tables.interval_mode0,tables.interval_other));
    }else return -1;
    return 0;
}
int t64v_rom_piece_step_internal(T64VRom *rom,uint8_t *b,int32_t arg,uint32_t *event)
{
    Context ctx;int rc;
    if(!rom || !b || !event || H(0x374)<1 || H(0x374)>20 || H(0x376)<1 || H(0x376)>32 ||
       H(0x358)<-10 || H(0x358)>20 || H(0x35a)<-64 || H(0x35a)>32)return -1;
    ctx.rom=rom;ctx.event=*event;
    rc=t64v_original_board_step_dispatch(b,arg,invoke,&ctx);if(rc!=4)return rc<0?rc:-1;
    *event=ctx.event;return 0;
}
int t64v_rom_piece_step_m494(T64VRom *rom,T64VOriginalSetupStateM468 *setup,
    T64VOriginalUpdateHandlerEntry *entry,T64VBoardCreateSlotM472 *slot,
    const T64VBoardStateM493 *current,T64VPieceStepM494 *out)
{
    uint8_t b[T64V_MARKED_ROWS_BOARD_BYTES];uint32_t event;unsigned i;int rc;
    T64VPieceStepM494 r={0};
    if(!rom || !setup || !entry || !slot || !current || !out)return -1;
    const T64VBoardBuffer regions[]={{rom,sizeof(*rom)},{rom->cache,rom->cache_size},{setup,sizeof(*setup)},
       {entry,sizeof(*entry)},{slot,sizeof(*slot)},{current,sizeof(*current)},{out,sizeof(*out)}};
    if(!t64v_board_buffers_disjoint(regions,sizeof(regions)/sizeof(regions[0])))return -1;
    if(!rom->file || !rom->fully_verified)return T64V_ROM_ERR_REVISION;
    i=current->next.active_index;
    if(i>=4 || current->completed || current->next.branch!=3 || current->next.stop_pc!=0x8001330CU ||
       entry->source_stop_pc!=current->next.stop_pc || current->step_a1!=1 || current->step_ra!=0x800134D8U ||
       !t64v_board_sweep_scene(setup->scene,entry->parent.source_selected_pc,entry->parent.source_after_jal_register_a0) || current->next.s0!=entry->parent.source_player_addresses[i] ||
       current->next.a0!=current->next.s0 || current->next.ra!=0x80013C04U ||
       entry->source_parent_sp_after_alloc<112U || current->next.sp!=entry->source_parent_sp_after_alloc-88U ||

       memcmp(setup->scene,entry->parent.source_scene_be64,64))return -1;
    memcpy(b,slot->boards[i],sizeof(b));
    if(!b[0x314] || H(0x312)!=(int16_t)i || H(0x318)!=0 || H(0x31a)!=0 ||
       current->saved_y!=(uint32_t)(int32_t)H(0x35a) || current->phase_valid!=(uint32_t)!b[0x2c5] ||
       H(0x374)<1 || H(0x374)>20 || H(0x376)<1 || H(0x376)>32 ||
       H(0x358)<-10 || H(0x358)>20 || H(0x35a)<-64 || H(0x35a)>32 ||
       b[0x314]!=entry->parent.controller.player_status4[i] ||
       memcmp(b+0x320,entry->parent.controller.player_words_be4[i],4))return -1;
    event=setup->event;
    rc=t64v_rom_piece_step_internal(rom,b,1,&event);if(rc)return rc;
    r.stop_pc=0x800134D8U;r.helper_calls=4;r.return_sp=current->next.sp;r.return_ra=current->step_ra;
    memcpy(slot->boards[i],b,sizeof(b));setup->event=event;entry->source_stop_pc=r.stop_pc;*out=r;return 0;
}
#undef H
#undef W
