#ifndef T64V_MARKED_ROWS_H
#define T64V_MARKED_ROWS_H
#include <stdint.h>
#include <stddef.h>

/* Original owner ROM MIPS 0x80016D00..0x80016FCC marked-row
 * metadata processing. It does not directly delete grid cells.
 * board: original-big-endian board-relative RAM image >=0x900.
 * Caller bounds: 0<=height<=32; 0<=width<=20.
 */
#define T64V_MARKED_ROWS_BOARD_BYTES 0x900U
uint32_t t64v_read_be32(const uint8_t *data);
int16_t t64v_read_be16(const uint8_t *data);
void t64v_write_be32(uint8_t *data,uint32_t value);
void t64v_write_be16(uint8_t *data,int16_t value);

/* Original function returns void. original_table_value is from
 * verified owner ROM resident 0x800459A0+4*markedRowCount when
 * original board+0x346 is 0.
 * event_word represents original global RAM 0x800DEB98.
 */
void t64v_consume_original_marked_rows(
    uint8_t board[T64V_MARKED_ROWS_BOARD_BYTES],
    uint32_t original_table_value,
    uint32_t *event_word);
#endif
