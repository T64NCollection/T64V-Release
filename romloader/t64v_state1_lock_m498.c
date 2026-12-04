#include "t64v_state1_lock_m498.h"
#include "t64v_lock_bridge.h"
#include "t64v_shape5_rom.h"
#include "t64v_marked_rows_rom.h"
#include "t64v_next_piece.h"
#include "../src/recovered/full_rows.h"
#include "../src/recovered/shape5.h"
#include "../src/recovered/piece_promote.h"
#define H(o) t64v_read_be16(b+(o))
#define W(o,v) t64v_write_be16(b+(o),(v))
int t64v_rom_state1_lock_m498(T64VRom *rom,uint8_t *b,
    const uint8_t *desc,uint8_t invert,uint32_t *event)
{
    uint8_t shape[25];int rc,scale,start,end;uint32_t bounds;
    if(!rom || !b || !desc || !event || H(0x318)!=1 || H(0x31a)!=1 || H(0x354) ||
       H(0x374)<1 || H(0x374)>20 || H(0x376)<1 || H(0x376)>32 ||
       H(0x312)<0 || H(0x312)>3)return -1;
    T64VOriginalLockState lock={
        .active={H(0x34a),H(0x34e),H(0x358),H(0x35a)},
        .active_group=H(0x348),.active_variant=H(0x34c),.display_selector=H(0x352),
        .alternate_tables=b[0x2c4],.board_width=H(0x374),.board_height=H(0x376),
        .occupied=b+0x378};
    /* Scan bounds use logical selector, not writer's display selector. */
    rc=t64v_rom_shape5_load(rom,H(0x348),H(0x34c),H(0x350),b[0x2c4],shape);
    if(rc)return rc;
    bounds=t64v_shape5_packed_bounds(shape);scale=H(0x34a)?2:1;
    start=H(0x35a)+(int)(bounds>>24)*scale;
    end=H(0x35a)+((int)((bounds>>16)&255U)+1)*scale;
    if(start<0 || end>H(0x376) || start>=end)return -1;
    W(0x2ea,(int16_t)(uint16_t)((uint16_t)H(0x2ea)+1U));
    rc=t64v_rom_lock_shape(rom,&lock);if(rc)return rc;
    T64VFullRowScanner scanner={H(0x374),b+0x378,b+0x8c8};
    if(t64v_mark_full_rows(&scanner,start,end)){
        rc=t64v_marked_rows_from_rom(rom,b,T64V_MARKED_ROWS_BOARD_BYTES,event);if(rc)return rc;
        W(0x340,20);W(0x31a,2);
    }else W(0x31a,4);
    T64VPiecePromotion p={
        .preview_group=H(0x366),.preview_size_flag=H(0x368),
        .preview_position_x=H(0x36a),.preview_position_y=H(0x36c),
        .preview_variant=H(0x36e),.preview_extra=H(0x370),
        .preview_selector=H(0x372),.original_interval=H(0x326)};
    t64v_promote_preview_piece(&p);
    W(0x348,p.active_group);W(0x34a,p.active_size_flag);
    W(0x34c,p.active_variant);W(0x34e,p.active_extra);
    W(0x350,p.active_selector);W(0x352,p.active_display_selector);
    W(0x354,p.pending_offset);W(0x356,p.other_offset);
    W(0x358,p.piece_x);W(0x35a,p.piece_y);W(0x35e,p.remaining_interval);
    W(0x360,p.lock_countdown);W(0x362,p.field_362);W(0x364,p.field_364);
    T64VNextPieceState next={
        .seed_a=t64v_read_be32(b+0x14),.board_mode=H(0x2e6),.mode_index=H(0x312),
        .piece_counter=H(0x310),.global_invert=invert,.bio_record_valid=desc[0x27],
        .bio_record_value=t64v_read_be16(desc+0x24),.alternate_tables=b[0x2c4],
        .random_extra=b[0x2c6],.random_orientation=b[0x2c7],.board_width=H(0x374),
        .special_height=b[0x2c5],.preview_group=H(0x366),.preview_size=H(0x368),
        .preview_x=H(0x36a),.preview_y=H(0x36c),.preview_variant=H(0x36e),
        .preview_extra=H(0x370),.preview_selector=H(0x372)};
    rc=t64v_next_piece_generate(rom,&next);if(rc)return rc;
    t64v_write_be32(b+0x14,next.seed_a);W(0x310,next.piece_counter);
    W(0x366,next.preview_group);W(0x368,next.preview_size);W(0x36a,next.preview_x);
    W(0x36c,next.preview_y);W(0x36e,next.preview_variant);W(0x370,next.preview_extra);
    W(0x372,next.preview_selector);return 0;
}
#undef H
#undef W
