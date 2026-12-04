#include "t64v_lateral_bridge.h"
#include "t64v_shape5_rom.h"
#include "../src/recovered/collision5.h"

typedef struct {
    const uint8_t *shape;
    const T64VOriginalLateralStep *source;
} PlacementCtx;

static int32_t place(void *opaque,const T64VHorizontalMoveState *s,
                     int16_t selector,int32_t dx,int32_t dy) {
    PlacementCtx *ctx=(PlacementCtx *)opaque;
    T64VCollisionBoard placement;
    (void)selector; /* Original caller never changes shape selector. */
    placement.shape_size_flag=ctx->source->shape_size_flag;
    placement.board_width=ctx->source->board_width;
    placement.board_height=ctx->source->board_height;
    placement.piece_x=s->piece_x;
    placement.piece_y=ctx->source->piece_y;
    placement.occupied=ctx->source->occupied;
    return t64v_can_place_shape5(&placement,ctx->shape,dx,dy);
}

int t64v_lateral_step_from_rom(T64VRom *rom,T64VOriginalLateralStep *board) {
    uint8_t shape[25];
    T64VHorizontalMoveState next;
    PlacementCtx ctx;
    int rc;
    if(!rom || !board || !board->occupied) return T64V_ROM_ERR_PARAM;
    if(!rom->fully_verified || !rom->file) return T64V_ROM_ERR_REVISION;
    if(board->board_width<=0 || board->board_width>20 ||
       board->board_height<=0 || board->board_height>32)
        return T64V_ROM_ERR_PARAM;
    rc=t64v_rom_shape5_load(rom,board->shape_group,
         board->shape_variant,board->move.selector,
         board->alternate_tables,shape);
    if(rc!=T64V_ROM_OK) return rc;
    next=board->move;
    ctx.shape=shape;
    ctx.source=board;
    t64v_horizontal_move(&next,place,&ctx);
    board->move=next;
    return T64V_ROM_OK;
}
