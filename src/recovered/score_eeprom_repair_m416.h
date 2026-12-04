#ifndef T64V_SCORE_EEPROM_REPAIR_M416_H
#define T64V_SCORE_EEPROM_REPAIR_M416_H
#include <stddef.h>
#include <stdint.h>

/* Nintendo original Japanese Tetris64 source 0x80025390..253EC:
 * initialize decoded 388B source RAM with 'TT64', 24 zero flag
 * bytes, N64 original 45 rank entries from nested 0x8002524C,
 * ORIGINAL 388B encoder 0x8000CEC0, and 4B trailer as encoder V0.
 *
 * The caller MUST supply the 5×4 null-terminated initials from
 * the authenticated ORIGINAL user cartridge's source pointer table
 * at N64 0x800482A0 (addresses point into original ROM string data).
 * Do not embed original Nintendo ROM string assets in native binary.
 *
 * This helper only outputs two CALLER-OWNED, mutable, synthetic RAM
 * arrays when complete and valid. NO EEPROM, Vita file or save writes.
 * All buffers preflight then commit atomically. Return0 or -1.
 * Original N64 source did not check memory bounds.
 */
#define T64V_SCORE_REPAIR_STAGE_M416 392U
#define T64V_SCORE_REPAIR_WORK_M416 388U
#define T64V_SCORE_REPAIR_NAMES_M416 20U
int t64v_original_score_eeprom_repair_m416(
    uint8_t *original_stage,size_t stage_bytes,
    uint8_t *original_work,size_t work_bytes,
    const uint8_t *original_rom_initials,size_t initials_bytes);
#endif
