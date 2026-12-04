#include "t64v_rotation_bridge.h"
#include "t64v_shape5_rom.h"
#include "../src/recovered/rotation_kick.h"
#include "../src/recovered/rotation_bounds.h"
#include "../src/recovered/collision5.h"

typedef struct {
    const T64VOriginalRotation *board;
    const uint8_t *pattern;
    int boundary_only;
} ProbeCtx;

static int32_t test_position(void *opaque,int32_t candidate_selector,
                              int32_t dx,int32_t dy) {
    const ProbeCtx *ctx=(const ProbeCtx *)opaque;
    const T64VOriginalRotation *b=ctx->board;
    T64VCollisionBoard collision;
    (void)candidate_selector; /* Pattern resolved with this selector. */
    if(ctx->boundary_only) {
        return t64v_rotation_fits_width(ctx->pattern,b->shape_size_flag,
                                       b->board_width,b->piece_x,dx);
    }
    collision.shape_size_flag=b->shape_size_flag;
    collision.board_width=b->board_width;
    collision.board_height=b->board_height;
    collision.piece_x=b->piece_x;
    collision.piece_y=b->piece_y;
    collision.occupied=b->occupied;
    return t64v_can_place_shape5(&collision,ctx->pattern,dx,dy);
}

int t64v_original_rotation_try(T64VRom *rom,
                               const T64VOriginalRotation *board,
                               int32_t candidate_selector,
                               int use_boundary_only,
                               int32_t *offset,
                               int32_t *success) {
    uint8_t pattern[25];
    T64VRotationKickSettings settings;
    ProbeCtx ctx;
    int rc;
    int32_t next_offset;
    if(!rom || !board || !offset || !success || !board->occupied)
        return T64V_ROM_ERR_PARAM;
    if(!rom->fully_verified || !rom->file)
        return T64V_ROM_ERR_REVISION;
    if(board->board_width<=0 || board->board_width>20 ||
       board->board_height<=0 || board->board_height>32)
        return T64V_ROM_ERR_PARAM;
    rc=t64v_rom_shape5_load(rom,board->group,board->variant,
                            candidate_selector,board->alternate_tables,
                            pattern);
    if(rc!=T64V_ROM_OK)return rc;
    settings.doubled_size=board->shape_size_flag;
    settings.allow_kicks=board->allow_kicks;
    ctx.board=board;
    ctx.pattern=pattern;
    ctx.boundary_only=use_boundary_only!=0;
    next_offset=*offset;
    *success=t64v_find_rotation_kick(&settings,candidate_selector,
                                     test_position,&ctx,&next_offset);
    if(*success)*offset=next_offset;
    return T64V_ROM_OK;
}
