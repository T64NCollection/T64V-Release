#ifndef T64V_NEXT_PIECE_H
#define T64V_NEXT_PIECE_H
#include "t64v_rom_reader.h"
#include <stdint.h>

/*
 * Original Japanese Tetris 64 N64 VRAM 0x80015A38..0x80015CDC:
 * generate NEXT preview piece, then position it via 0x800161DC.
 *
 * Inputs mirror original board fields and two runtime-only global
 * inputs (0x800DEB6C toggle and bio record 0x8004E470+44*i).
 * NO original 5x5 shape data or original ROM selection tables are
 * embedded here: this runs only with fully-verified owner ROM.
 *
 * Record fields are supplied explicitly from future Vita platform
 * state: 'bio_record_valid' corresponds to byte +0x27 of original
 * selected record, and 'bio_record_value' to signed halfword +0x24.
 * These inputs are meaningful only for board mode 2.
 */
typedef struct {
    uint32_t seed_a;           /* board+0x14 */
    int16_t board_mode;        /* board+0x2E6 */
    int16_t mode_index;        /* board+0x312, selected Bio record index */
    int16_t piece_counter;     /* board+0x310 */
    uint8_t global_invert;     /* original global 0x800DEB6C */
    uint8_t bio_record_valid;  /* original runtime bio record +0x27 */
    int16_t bio_record_value;  /* original runtime bio record +0x24 */
    uint8_t alternate_tables; /* board+0x2C4 */
    uint8_t random_extra;     /* board+0x2C6 */
    uint8_t random_orientation; /* board+0x2C7 */
    int16_t board_width;      /* board+0x374 */
    uint8_t special_height;   /* board+0x2C5: starts 9 or 10 */
    int16_t preview_group;    /* board+0x366 */
    int16_t preview_size;     /* board+0x368 */
    int16_t preview_x;        /* board+0x36A */
    int16_t preview_y;        /* board+0x36C */
    int16_t preview_variant;  /* board+0x36E */
    int16_t preview_extra;    /* board+0x370 */
    int16_t preview_selector; /* board+0x372 */
} T64VNextPieceState;

/* Mutates state only on successful complete ROM-backed generation
 * and spawn position. Invalid original selector/ROM pointer returns
 * an error without applying partially selected preview fields.
 * Does NOT determine original game update cadence.
 */
int t64v_next_piece_generate(T64VRom *rom,T64VNextPieceState *state);
#endif
