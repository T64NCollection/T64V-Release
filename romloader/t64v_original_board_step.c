#include "t64v_original_board_step.h"
#include "t64v_shape5_rom.h"
#include "../src/recovered/collision5.h"

typedef struct {
    T64VRom *rom;
    const T64VOriginalBoardStep *board;
    const T64VGravityState *gravity;
    int error;
} PlacementContext;

static int32_t collision_from_rom(void *opaque, int16_t shape_selector,
                                   int32_t dx, int32_t dy) {
    PlacementContext *ctx=(PlacementContext *)opaque;
    uint8_t shape[25];
    T64VCollisionBoard placement;
    int rc=t64v_rom_shape5_load(ctx->rom,ctx->board->shape_group,
                     ctx->board->shape_variant,shape_selector,
                     ctx->board->alternate_tables,shape);
    if(rc!=T64V_ROM_OK) {
        ctx->error=rc;
        return 0;
    }
    placement.shape_size_flag=ctx->board->shape_size_flag;
    placement.board_width=ctx->board->board_width;
    placement.board_height=ctx->board->board_height;
    placement.piece_x=ctx->board->piece_x;
    placement.piece_y=ctx->gravity->piece_y;
    placement.occupied=ctx->board->occupied;
    return t64v_can_place_shape5(&placement,shape,dx,dy);
}

int t64v_original_board_step(T64VRom *rom, T64VOriginalBoardStep *board) {
    T64VGravityState next;
    PlacementContext ctx;
    if(!rom || !board || !board->occupied) return T64V_ROM_ERR_PARAM;
    if(!rom->fully_verified || !rom->file) return T64V_ROM_ERR_REVISION;
    if(board->board_width<=0 || board->board_width>20 ||
       board->board_height<=0) return T64V_ROM_ERR_PARAM;
    next=board->gravity;
    ctx.rom=rom;
    ctx.board=board;
    ctx.gravity=&next;
    ctx.error=T64V_ROM_OK;
    t64v_gravity_update(&next,collision_from_rom,&ctx);
    if(ctx.error!=T64V_ROM_OK) return ctx.error;
    board->gravity=next;
    return T64V_ROM_OK;
}
