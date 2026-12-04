#include "t64v_board_create_display_m475.h"
#include "t64v_drop_tables.h"
#include "t64v_board_buffers_internal.h"
#include "../src/recovered/drop_timing.h"
#include <string.h>

/* Source 18F24 emits 57 command pairs for one player and 39 for each
 * multiplayer board. Keep one list in scratch until the ROM reads and
 * destination bounds have succeeded. */
typedef struct {
    uint8_t bytes[57U * 8U];
    size_t used;
    uint32_t offsets[5];
} BoardLists;

static void command(BoardLists *lists, uint32_t first, uint32_t second)
{
    if (lists->used < sizeof(lists->bytes)) {
        t64v_write_be32(lists->bytes + lists->used, first);
        t64v_write_be32(lists->bytes + lists->used + 4U, second);
    }
    lists->used += 8U;
}

static uint32_t coordinate(int32_t x, int32_t y)
{
    uint32_t column = ((uint32_t)x * 4U) & 0xFFFU;
    uint32_t row = ((uint32_t)y * 4U) & 0xFFFU;
    return (column << 12) | row;
}

static void rectangle(BoardLists *lists, int32_t left, int32_t top,
                      int32_t right, int32_t bottom,
                      uint32_t texture_origin, uint32_t texture_step)
{
    command(lists, 0xE4000000U | coordinate(right, bottom), coordinate(left, top));
    command(lists, 0xB4000000U, texture_origin);
    command(lists, 0xB3000000U, texture_step);
}

static void end_list(BoardLists *lists)
{
    command(lists, 0xB8000000U, 0U);
}

static uint32_t texture_row(int32_t distance)
{
    return ((uint32_t)distance * 8U) & 0xFFFFU;
}

static void player_frame(BoardLists *lists, int32_t x, int32_t top,
                         int32_t right, int32_t bottom, int32_t board_bottom,
                         int32_t start_line, int multiplayer, uint32_t player_list)
{
    const uint32_t inner_step = 0x10000400U;
    const uint32_t outer_step = 0x10000100U;
    int32_t outer_top = top - 3;

    command(lists, 0x06000000U, 0x80046088U);
    rectangle(lists, x - 1, top - 1, right, top - 1, 0U, inner_step);
    rectangle(lists, x - 1, bottom, right, bottom, 0U, inner_step);
    rectangle(lists, x - 1, top, x - 1, bottom - 1, 0U, inner_step);
    rectangle(lists, right, top, right, bottom - 1, 0U, inner_step);

    command(lists, 0x06000000U, player_list);
    rectangle(lists, x - 3, outer_top, right + 2, top - 2, 0U, outer_step);
    rectangle(lists, x - 3, bottom + 1, right + 2, bottom + 2,
              texture_row(bottom + 1 - outer_top), outer_step);
    rectangle(lists, x - 3, top - 1, x - 2, bottom,
              texture_row(top - 1 - outer_top), outer_step);
    rectangle(lists, right + 1, top - 1, right + 2, bottom,
              texture_row(top - 1 - outer_top), outer_step);
    rectangle(lists, x - 1, start_line, right, start_line,
              texture_row(start_line - outer_top), outer_step);
    if (multiplayer) {
        rectangle(lists, x - 1, board_bottom, right, board_bottom,
                  texture_row(board_bottom - outer_top), outer_step);
    }
    command(lists, 0x06000000U, 0x80045A48U);
    end_list(lists);
}

/* 18D04 at this call site receives (27,212)-(99,226) and a one-pixel
 * margin in both axes. Its width of 72 selects shift 5. */
static void single_player_panel_border(BoardLists *lists)
{
    const uint32_t step = UINT32_C(1) << (5U + 5U + 16U);
    const uint32_t right_origin = (99U - 26U) << (5U + 16U);

    command(lists, 0x06000000U, 0x800460D8U);
    rectangle(lists, 26, 211, 100, 212, 0U, step);
    rectangle(lists, 26, 226, 100, 227, 0U, step);
    rectangle(lists, 26, 212, 27, 226, 0U, step);
    rectangle(lists, 99, 212, 100, 226, right_origin, step);
    end_list(lists);
}

static void build_lists(BoardLists *lists, const uint8_t *board,
                        int multiplayer, uint32_t player_list)
{
    int32_t x = t64v_read_be16(board + 0x31C);
    int32_t y = t64v_read_be16(board + 0x31E);
    int32_t right = x + 8 * (int32_t)t64v_read_be16(board + 0x374);
    int32_t board_bottom = y + 8 * (int32_t)t64v_read_be16(board + 0x376);
    int32_t bottom = board_bottom + (multiplayer ? 17 : 0);

    lists->offsets[0] = 0U;
    rectangle(lists, x, y + 80, right, bottom, 0U, 0U);
    end_list(lists);

    lists->offsets[3] = (uint32_t)lists->used;
    player_frame(lists, x, y + 48, right, bottom, board_bottom, y + 79,
                 multiplayer, player_list);
    lists->offsets[2] = (uint32_t)lists->used;
    if (!multiplayer)
        rectangle(lists, 27, 16, 99, 122, 0U, 0U);
    end_list(lists);

    lists->offsets[1] = (uint32_t)lists->used;
    if (!multiplayer) {
        rectangle(lists, 27, 212, 99, 226, 0U, 0U);
        end_list(lists);
    }
    lists->offsets[4] = (uint32_t)lists->used;
    if (!multiplayer)
        single_player_panel_border(lists);
}

static void initialize_options(uint8_t *board, const uint8_t *scene, uint16_t seed)
{
    /* 12D0C..12D58 permutes the eight option bytes. The last SB
     * executes in the call delay slot of the reset helper 129F4. */
    static const uint8_t option_order[8] = {3, 1, 6, 7, 4, 5, 2, 0};
    static const uint16_t zero_fields[] = {
        0x300, 0x304, 0x308, 0x2FE, 0x2FA, 0x30A, 0x30C,
        0x8EC, 0x316, 0x318, 0x31A
    };
    for (size_t i = 0; i < sizeof(option_order); ++i)
        board[0x2C4 + i] = scene[0x150 + option_order[i]];
    for (size_t i = 0; i < sizeof(zero_fields) / sizeof(zero_fields[0]); ++i)
        t64v_write_be16(board + zero_fields[i], 0);

    t64v_write_be16(board + 0x310, (int16_t)seed);
    t64v_write_be16(board + 0x2F6, 3);
    t64v_write_be16(board + 0x2FC, 2);
    board[0x32A] = 0;
    board[0x32B] = 0;
    t64v_write_be16(board + 0x324, 1);
}

int t64v_rom_board_create_display_m475(
    T64VRom *rom, const T64VOriginalSetupStateM468 *setup,
    T64VBoardCreatePrefixM471 *prefix, T64VBoardCreateSlotM472 *slot,
    T64VBoardDisplayArenaM475 *arena)
{
    if (!rom || !setup || !prefix || !slot || !arena)
        return T64V_ROM_ERR_PARAM;
    const T64VBoardBuffer regions[] = {
        {rom, sizeof(*rom)}, {setup, sizeof(*setup)}, {prefix, sizeof(*prefix)},
        {slot, sizeof(*slot)}, {arena, sizeof(*arena)}, {arena->bytes, arena->capacity},
        {rom->cache, rom->cache_size}
    };
    if (!arena->bytes || !t64v_board_buffers_disjoint(regions, sizeof(regions) / sizeof(regions[0])))
        return T64V_ROM_ERR_PARAM;
    if (!rom->file || !rom->fully_verified)
        return T64V_ROM_ERR_REVISION;
    int16_t count = t64v_read_be16(setup->scene + 4);
    if (slot->stop_pc != 0x80012CF8U || slot->index >= 4U ||
        slot->active_ordinal > slot->index || count < 1 || count > 4 ||
        prefix->stop_pc != 0x80012AE4U || prefix->shared_random > UINT16_MAX ||
        !slot->current_board || (slot->current_board & 3U))
        return T64V_ROM_ERR_PARAM;
    uint8_t *board = slot->boards[slot->index];
    int16_t player = t64v_read_be16(board + 0x312);
    if (board[0x314] != 1U || board[0x315] != 1U || player < 0 || player >= 4)
        return T64V_ROM_ERR_PARAM;

    uint32_t start = prefix->global_word ? T64V_BOARD_DISPLAY_BASE : arena->cursor;
    if (start < T64V_BOARD_DISPLAY_BASE || (start & 7U))
        return T64V_ROM_ERR_BOUND;
    size_t offset = (size_t)(start - T64V_BOARD_DISPLAY_BASE);
    uint8_t pointer_bytes[4];
    T64VDropTables timing;
    /* Original LW at 19128 selects one of four pointers in the owner ROM.
     * 0x800462C8 - 0x7FFFF400 = canonical file offset 0x46EC8. */
    int rc = t64v_rom_read(rom, 0x46EC8U + 4U * (uint32_t)player,
                           pointer_bytes, sizeof(pointer_bytes));
    if (rc != T64V_ROM_OK)
        return rc;
    rc = t64v_drop_tables_load(rom, &timing);
    if (rc != T64V_ROM_OK)
        return rc;

    BoardLists lists = {0};
    build_lists(&lists, board, count >= 2, t64v_read_be32(pointer_bytes));
    if (lists.used > sizeof(lists.bytes) || lists.used > UINT32_MAX - start ||
        offset > arena->capacity || lists.used > arena->capacity - offset)
        return T64V_ROM_ERR_BOUND;

    /* All fallible reads and bounds checks precede publishing the list,
     * its five guest addresses and the state consumed by the next call. */
    memcpy(arena->bytes + offset, lists.bytes, lists.used);
    for (unsigned i = 0; i < 5; ++i)
        t64v_write_be32(board + 4U * i, start + lists.offsets[i]);
    prefix->global_word = 0U;
    arena->cursor = start + (uint32_t)lists.used;
    initialize_options(board, setup->scene, (uint16_t)prefix->shared_random);
    uint16_t interval = t64v_drop_interval_for_mode(
        t64v_read_be16(board + 0x2E8), t64v_read_be16(board + 0x32E),
        timing.interval_mode0, timing.interval_other);
    t64v_write_be16(board + 0x326, (int16_t)interval);
    slot->stop_pc = 0x80012D64U;
    return T64V_ROM_OK;
}
