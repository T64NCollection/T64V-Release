#ifndef T64V_DROP_TABLES_H
#define T64V_DROP_TABLES_H
#include "t64v_rom_reader.h"
#include <stdint.h>

/* These are empty in executable until populated from the owner's
 * independently SHA-256-verified original Tetris 64 ROM.
 * The source/distribution never contains the original 47 bytes.
 */
typedef struct {
    uint8_t interval_mode0[16];
    uint8_t interval_other[31];
} T64VDropTables;

/* t64v_rom_open MUST have successfully verified the supported ROM first.
 * This function reads only, without caching or writing ROM-derived files.
 */
int t64v_drop_tables_load(T64VRom *rom, T64VDropTables *tables);
#endif
