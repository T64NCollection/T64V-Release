#ifndef T64V_SCORE_GLOBAL_STATUS_NOTIFY_M409_H
#define T64V_SCORE_GLOBAL_STATUS_NOTIFY_M409_H
#include <stddef.h>
#include <stdint.h>

/* Original Japanese Nintendo64 Tetris64 0x80025FF0..0x80026064.
 * Original N64 global ptr 0x8013FD94 points to a struct with
 * signed16 count at +0x0E. Original fixed status-record bytes
 * start at original address 0x80143440, with 8-byte stride and
 * status byte at +6. These are MUTABLE caller-supplied globals,
 * not a Nintendo ROM table, and are never included in Vita VPKs.
 *
 * If signed count<=0: no reads/writes, return 0.
 * If count>0: change only byte+6 of each of count records:
 *     statuses 0,4,6 are preserved; all other U8 values ->6.
 * Return original V0 counter (=count) on successful simulation.
 * Return -1, with no modifications, when nonzero count's buffer
 * is null or shorter than count*8. Source N64 lacked this guard;
 * native port must refuse malformed state safely.
 */
int t64v_original_score_global_status_notify_m409(
    int16_t original_signed_count,
    uint8_t *original_records, size_t original_records_bytes);
#endif
