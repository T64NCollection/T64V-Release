#ifndef T64V_ALTERNATE_DYNAMIC_DL_TABLE_H
#define T64V_ALTERNATE_DYNAMIC_DL_TABLE_H
#include <stddef.h>
#include <stdint.h>
/* Recover the runtime RAM table base used at original C7E4, from original
 * C704/C708 and C4B8/C4BC identical LUI+ADDIU pairs. Does not dereference N64 RAM or map ROM bytes. */
int t64v_alternate_dynamic_dl_table_base(const uint8_t *rom,
    size_t rom_size, uint32_t *out_n64_ram_address);
/* Given original a2 selector, compute the 32-bit wrapped RAM word address
 * read by original C7EC. The RAM provider is an external responsibility. */
uint32_t t64v_alternate_dynamic_dl_word_address(uint32_t base,
    uint32_t selector);
#endif
