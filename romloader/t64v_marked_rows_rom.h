#ifndef T64V_MARKED_ROWS_ROM_H
#define T64V_MARKED_ROWS_ROM_H
#include "t64v_rom_reader.h"
#include "../src/recovered/marked_rows.h"
#include <stdint.h>
#include <stddef.h>

/* Validate original board and apply owner-ROM-first 0x80016D00
 * marked-row metadata transition. ROM bonus data only from
 * validated owner ROM 0x800459A0+4*markedRowCount.
 * Does not remove cells from the playfield yet.
 * On error: no mutations to board or event word.
 */
int t64v_marked_rows_from_rom(T64VRom *rom,uint8_t *board,
                              size_t board_bytes,uint32_t *event_word);
#endif
