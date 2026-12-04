#include "t64v_board_create_grid_m476.h"
#include "t64v_row_generator_rom.h"
#include "../src/recovered/board_rng.h"
#include "../src/recovered/board_row_generator.h"
#include "../src/recovered/postclear_reset.h"
#include <string.h>

enum { CELL_GRID = 0x378, CELL_EFFECTS = 0x620, STRIDE = 20 };
_Static_assert(CELL_GRID + (T64V_ROW_GENERATOR_MAX_HEIGHT - 1) * STRIDE
               + 2 * STRIDE <= CELL_EFFECTS, "primary grid clear exceeds allocation");

static void clear_grid(uint8_t *board, unsigned width, unsigned height)
{
    /* 16908 clears twice the width in the primary array, but advances
     * both row pointers by 20. Preserve that overlap on wide boards. */
    memset(board + 0x12C, 0, 4U * height);
    memset(board + 0x1B4, 0, 4U * height);
    memset(board + 0x23C, 0, 4U * height);
    for (unsigned row = 0; row < height; ++row) {
        memset(board + CELL_GRID + row * STRIDE, 0, 2U * width);
        memset(board + CELL_EFFECTS + row * STRIDE, 0, width);
    }
    t64v_original_reset_marked_rows(board);
}

static int unjoined(uint8_t cell)
{
    return cell != 0 && (cell & 0xF0U) == 0;
}

static void join_giga_cells(uint8_t *board, int width, int height, int first_row)
{
    /* The original tries a square before a vertical pair. A failed
     * square draw still allows a fresh draw for the vertical pair.
     * Color comes from the top-left cell in both cases. */
    uint32_t seed = t64v_read_be32(board + 0x18);
    for (int row = first_row; row + 1 < height; ++row) {
        for (int col = 0; col < width; ++col) {
            uint8_t *cell = board + CELL_GRID + row * STRIDE + col;
            if (!unjoined(cell[0]) || !unjoined(cell[STRIDE]))
                continue;
            uint8_t color = cell[0];
            if (col + 1 < width && unjoined(cell[1]) && unjoined(cell[STRIDE + 1]) &&
                t64v_board_rng_b(&seed) < 0x8000U) {
                cell[0] = color | 0x10U;
                cell[1] = color | 0x20U;
                cell[STRIDE] = color | 0x40U;
                cell[STRIDE + 1] = color | 0x80U;
                ++col;
            } else if (t64v_board_rng_b(&seed) < 0x8000U) {
                cell[0] = color | 0x30U;
                cell[STRIDE] = color | 0xC0U;
            }
        }
    }
    t64v_write_be32(board + 0x18, seed);
}

int t64v_rom_board_create_grid_m476(T64VRom *rom, T64VBoardCreateSlotM472 *slot)
{
    if (!rom || !slot)
        return T64V_ROM_ERR_PARAM;
    uintptr_t r = (uintptr_t)rom, s = (uintptr_t)slot;
    if ((r <= s && s - r < sizeof(*rom)) || (s < r && r - s < sizeof(*slot)))
        return T64V_ROM_ERR_PARAM;
    if (!rom->file || !rom->fully_verified)
        return T64V_ROM_ERR_REVISION;
    if (slot->index >= 4U || slot->active_ordinal > slot->index ||
        slot->stop_pc != 0x80012D64U || !slot->current_board || (slot->current_board & 3U))
        return T64V_ROM_ERR_PARAM;
    uint8_t *destination = slot->boards[slot->index];
    if (destination[0x314] != 1U || destination[0x315] != 1U)
        return T64V_ROM_ERR_PARAM;
    int width = t64v_read_be16(destination + 0x374);
    int height = t64v_read_be16(destination + 0x376);
    if (width < 1 || width > STRIDE || height < 1 || height > T64V_ROW_GENERATOR_MAX_HEIGHT)
        return T64V_ROM_ERR_BOUND;

    uint8_t rows = 0;
    if (t64v_read_be16(destination + 0x2E8) != 0) {
        int index = t64v_read_be16(destination + 0x2F0);
        /* 0x80045998..0x8004599F, immediately before the scoring table. */
        if (index < 0 || index >= 8)
            return T64V_ROM_ERR_BOUND;
        int rc = t64v_rom_read(rom, 0x46598U + (uint32_t)index, &rows, 1U);
        if (rc != T64V_ROM_OK)
            return rc;
        if ((int)rows > height)
            return T64V_ROM_ERR_BOUND;
    }

    uint8_t board[T64V_MARKED_ROWS_BOARD_BYTES];
    memcpy(board, destination, sizeof(board));
    clear_grid(board, (unsigned)width, (unsigned)height);
    for (int row = height - rows; row < height; ++row) {
        int rc = t64v_rom_generate_board_row(rom, board, row);
        if (rc != T64V_ROM_OK)
            return rc;
    }
    if (rows && t64v_read_be16(board + 0x2E6) == 1)
        join_giga_cells(board, width, height, height - rows);

    /* 12D6C..12D74 seeds the preview group and size for 15A38. */
    t64v_write_be16(board + 0x366, 4);
    t64v_write_be16(board + 0x368, 0);
    memcpy(destination, board, sizeof(board));
    slot->stop_pc = 0x80012D78U;
    return T64V_ROM_OK;
}
