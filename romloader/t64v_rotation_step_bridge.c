#include "t64v_rotation_step_bridge.h"
#include "t64v_rotation_bridge.h"
#include "t64v_spawn_bridge.h"
#include "t64v_shape5_rom.h"

typedef struct {
    T64VRom *rom;
    const T64VOriginalRotationFrame *frame;
    int error;
} StepContext;

static int32_t try_piece_rotation(void *opaque,
                                  const T64VRotationStepState *step,
                                  int32_t selector,int boundary_only,
                                  int32_t *chosen_offset) {
    StepContext *ctx=(StepContext *)opaque;
    T64VOriginalRotation b={0};
    int32_t accepted=0;
    int rc;
    if(ctx->error!=T64V_ROM_OK)return 0;
    b.group=ctx->frame->group;
    b.variant=ctx->frame->variant;
    b.shape_size_flag=ctx->frame->shape_size_flag;
    b.piece_x=step->piece_x;
    b.piece_y=step->piece_y;
    b.board_width=ctx->frame->board_width;
    b.board_height=ctx->frame->board_height;
    b.alternate_tables=ctx->frame->alternate_tables;
    b.allow_kicks=ctx->frame->allow_kicks;
    b.occupied=ctx->frame->occupied;
    rc=t64v_original_rotation_try(ctx->rom,&b,selector,boundary_only,
                                  chosen_offset,&accepted);
    if(rc!=T64V_ROM_OK)ctx->error=rc;
    return accepted;
}

static void adjust_original_spawn_y(void *opaque,
                                    T64VRotationStepState *step,
                                    int32_t which) {
    StepContext *ctx=(StepContext *)opaque;
    T64VSpawnFromRom b={0};
    int rc;
    if(ctx->error!=T64V_ROM_OK)return;
    b.positions.board_width=ctx->frame->board_width;
    b.positions.special_height=ctx->frame->special_height;
    b.positions.active_size=ctx->frame->shape_size_flag;
    b.positions.active_x=step->piece_x;
    b.positions.active_y=step->piece_y;
    b.active_group=ctx->frame->group;
    b.active_variant=ctx->frame->variant;
    b.active_selector=step->logical_selector;
    b.alternate_tables=ctx->frame->alternate_tables;
    rc=t64v_spawn_from_rom(ctx->rom,&b,which);
    if(rc!=T64V_ROM_OK)ctx->error=rc;
    else {
        step->piece_x=b.positions.active_x;
        step->piece_y=b.positions.active_y;
    }
}

int t64v_rotation_step_from_rom(T64VRom *rom,
                                T64VOriginalRotationFrame *frame,
                                int use_boundary_only) {
    uint8_t check_shape[25];
    T64VRotationStepState next;
    StepContext ctx;
    int rc;
    if(!rom || !frame || !frame->occupied)return T64V_ROM_ERR_PARAM;
    if(!rom->fully_verified || !rom->file)return T64V_ROM_ERR_REVISION;
    if(frame->board_width<=0 || frame->board_width>20 ||
       frame->board_height<=0 || frame->board_height>32)
        return T64V_ROM_ERR_PARAM;
    /* Validate starting original shape before touching caller state. */
    rc=t64v_rom_shape5_load(rom,frame->group,frame->variant,
                           frame->step.logical_selector,
                           frame->alternate_tables,check_shape);
    if(rc!=T64V_ROM_OK)return rc;
    next=frame->step;
    ctx.rom=rom;ctx.frame=frame;ctx.error=T64V_ROM_OK;
    t64v_rotation_update(&next,use_boundary_only,try_piece_rotation,
                         adjust_original_spawn_y,&ctx);
    if(ctx.error!=T64V_ROM_OK)return ctx.error;
    frame->step=next;
    return T64V_ROM_OK;
}
