#include "piece_promote.h"

void t64v_promote_preview_piece(T64VPiecePromotion *s) {
    s->pending_offset=0;
    s->other_offset=0;
    s->lock_countdown=27;
    s->field_362=0;
    s->field_364=0;
    s->active_display_selector=s->preview_selector;
    s->active_selector=s->preview_selector;
    s->active_group=s->preview_group;
    s->active_size_flag=s->preview_size_flag;
    s->active_variant=s->preview_variant;
    s->active_extra=s->preview_extra;
    s->piece_x=s->preview_position_x;
    s->piece_y=s->preview_position_y;
    s->remaining_interval=s->original_interval;
}
