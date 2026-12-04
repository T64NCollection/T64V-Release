#include "t64v_board_create_loop_m477.h"
#include "t64v_board_create_grid_m476.h"
#include "t64v_board_buffers_internal.h"
#include "t64v_next_piece.h"
#include "../src/recovered/piece_promote.h"

int t64v_rom_board_create_pieces_m477(
    T64VRom *rom, const T64VOriginalSetupStateM468 *setup,
    const T64VBoardCreateLayoutM474 *layout, T64VBoardCreateSlotM472 *slot)
{
    if (!rom || !setup || !layout || !slot)
        return T64V_ROM_ERR_PARAM;
    const T64VBoardBuffer regions[] = {
        {rom, sizeof(*rom)}, {setup, sizeof(*setup)}, {layout, sizeof(*layout)},
        {slot, sizeof(*slot)}, {rom->cache, rom->cache_size}
    };
    if (!t64v_board_buffers_disjoint(regions, sizeof(regions) / sizeof(regions[0])))
        return T64V_ROM_ERR_PARAM;
    if (!rom->file || !rom->fully_verified)
        return T64V_ROM_ERR_REVISION;
    if (slot->index >= 4U || slot->active_ordinal > slot->index ||
        slot->stop_pc != 0x80012D78U || !slot->current_board || (slot->current_board & 3U))
        return T64V_ROM_ERR_PARAM;

    uint8_t *board = slot->boards[slot->index];
    int16_t player = t64v_read_be16(board + 0x312);
    if (player < 0 || player >= 4 || board[0x314] != 1U || board[0x315] != 1U ||
        t64v_read_be16(board + 0x366) != 4 || t64v_read_be16(board + 0x368) != 0)
        return T64V_ROM_ERR_PARAM;
    const uint8_t *descriptor = layout->descriptors[player];
    T64VNextPieceState next = {
        .seed_a = t64v_read_be32(board + 0x14),
        .board_mode = t64v_read_be16(board + 0x2E6),
        .mode_index = player,
        .piece_counter = t64v_read_be16(board + 0x310),
        .global_invert = setup->scene[0x14C], /* global 800DEB6C */
        .bio_record_valid = descriptor[0x27],
        .bio_record_value = t64v_read_be16(descriptor + 0x24),
        .alternate_tables = board[0x2C4],
        .special_height = board[0x2C5],
        .random_extra = board[0x2C6],
        .random_orientation = board[0x2C7],
        .board_width = t64v_read_be16(board + 0x374),
        .preview_group = 4, .preview_size = 0,
        .preview_x = t64v_read_be16(board + 0x36A),
        .preview_y = t64v_read_be16(board + 0x36C),
        .preview_variant = t64v_read_be16(board + 0x36E),
        .preview_extra = t64v_read_be16(board + 0x370),
        .preview_selector = t64v_read_be16(board + 0x372)
    };
    int rc = t64v_next_piece_generate(rom, &next);
    if (rc != T64V_ROM_OK)
        return rc;
    T64VPiecePromotion first = {
        .preview_group = next.preview_group, .preview_size_flag = next.preview_size,
        .preview_position_x = next.preview_x, .preview_position_y = next.preview_y,
        .preview_variant = next.preview_variant, .preview_extra = next.preview_extra,
        .preview_selector = next.preview_selector,
        .original_interval = t64v_read_be16(board + 0x326)
    };
    t64v_promote_preview_piece(&first);
    rc = t64v_next_piece_generate(rom, &next);
    if (rc != T64V_ROM_OK)
        return rc;

    t64v_write_be32(board + 0x14, next.seed_a);
    t64v_write_be16(board + 0x310, next.piece_counter);
    t64v_write_be16(board + 0x348, first.active_group);
    t64v_write_be16(board + 0x34A, first.active_size_flag);
    t64v_write_be16(board + 0x34C, first.active_variant);
    t64v_write_be16(board + 0x34E, first.active_extra);
    t64v_write_be16(board + 0x350, first.active_selector);
    t64v_write_be16(board + 0x352, first.active_display_selector);
    t64v_write_be16(board + 0x354, first.pending_offset);
    t64v_write_be16(board + 0x356, first.other_offset);
    t64v_write_be16(board + 0x358, first.piece_x);
    t64v_write_be16(board + 0x35A, first.piece_y);
    t64v_write_be16(board + 0x35E, first.remaining_interval);
    t64v_write_be16(board + 0x360, first.lock_countdown);
    t64v_write_be16(board + 0x362, first.field_362);
    t64v_write_be16(board + 0x364, first.field_364);
    t64v_write_be16(board + 0x366, next.preview_group);
    t64v_write_be16(board + 0x368, next.preview_size);
    t64v_write_be16(board + 0x36A, next.preview_x);
    t64v_write_be16(board + 0x36C, next.preview_y);
    t64v_write_be16(board + 0x36E, next.preview_variant);
    t64v_write_be16(board + 0x370, next.preview_extra);
    t64v_write_be16(board + 0x372, next.preview_selector);
    ++slot->active_ordinal;
    ++slot->index;
    slot->stop_pc = slot->index == 4U ? 0x80012DB4U : 0x80012AE4U;
    return T64V_ROM_OK;
}

static int load_layout(T64VRom *rom, const T64VOriginalSetupStateM468 *setup,
                       const T64VBoardCreatePrefixM471 *prefix, T64VBoardCreateLoopM477 *loop)
{
    int count = t64v_read_be16(setup->scene + 4);
    if (count < 1 || count > 4)
        return T64V_ROM_ERR_PARAM;
    uint8_t ptr[4];
    int rc = t64v_rom_read(rom, 0x464D8U + 4U * ((uint32_t)count & 3U), ptr, sizeof(ptr));
    if (rc != T64V_ROM_OK)
        return rc;
    uint32_t base = t64v_read_be32(ptr);
    if (base != prefix->layout_pointer || loop->slot.active_ordinal >= (unsigned)count ||
        loop->slot.layout_record != base + 4U * loop->slot.active_ordinal)
        return T64V_ROM_ERR_PARAM;
    T64VBoardCreateLayoutM474 layout = loop->layout;
    layout.layout_record = loop->slot.layout_record;
    rc = t64v_rom_read(rom, layout.layout_record - 0x7FFFF400U, layout.layout_be4, sizeof(layout.layout_be4));
    if (rc != T64V_ROM_OK)
        return rc;
    if (t64v_original_board_create_layout_m474(setup, prefix, &loop->slot, &layout) != 0)
        return T64V_ROM_ERR_PARAM;
    loop->layout = layout;
    return T64V_ROM_OK;
}

int t64v_rom_board_create_loop_m477(
    T64VRom *rom, const T64VOriginalSetupStateM468 *setup,
    const T64VOriginalUpdateHandlerEntry *entry, T64VBoardCreatePrefixM471 *prefix,
    T64VBoardCreateLoopM477 *loop, const uint8_t *saved, size_t saved_bytes)
{
    if (!rom || !setup || !entry || !prefix || !loop || (!saved && saved_bytes))
        return T64V_ROM_ERR_PARAM;
    const T64VBoardBuffer regions[] = {
        {rom, sizeof(*rom)}, {setup, sizeof(*setup)}, {entry, sizeof(*entry)},
        {prefix, sizeof(*prefix)}, {loop, sizeof(*loop)}, {saved, saved_bytes},
        {loop->arena.bytes, loop->arena.capacity}, {rom->cache, rom->cache_size}
    };
    if (!t64v_board_buffers_disjoint(regions, sizeof(regions) / sizeof(regions[0])))
        return T64V_ROM_ERR_PARAM;
    if (!rom->file || !rom->fully_verified)
        return T64V_ROM_ERR_REVISION;
    T64VBoardCreateSlotM472 *slot = &loop->slot;
    while (slot->index < 4U) {
        int rc;
        switch (slot->stop_pc) {
        case 0x80012AE4U:
            rc = t64v_original_board_create_slot_m472(setup, entry, prefix, slot, saved, saved_bytes);
            break;
        case 0x80012B90U:
            rc = t64v_original_board_create_progress_m473(setup, slot);
            break;
        case 0x80012BA8U:
            rc = load_layout(rom, setup, prefix, loop);
            break;
        case 0x80012CF8U:
            rc = t64v_rom_board_create_display_m475(rom, setup, prefix, slot, &loop->arena);
            break;
        case 0x80012D64U:
            rc = t64v_rom_board_create_grid_m476(rom, slot);
            break;
        case 0x80012D78U:
            rc = t64v_rom_board_create_pieces_m477(rom, setup, &loop->layout, slot);
            break;
        default:
            return T64V_ROM_ERR_PARAM;
        }
        if (rc != T64V_ROM_OK)
            return rc;
    }
    return slot->index == 4U && slot->stop_pc == 0x80012DB4U ? T64V_ROM_OK : T64V_ROM_ERR_PARAM;
}
