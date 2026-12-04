#ifndef T64V_MENU_GEOMETRY_INTERNAL_H
#define T64V_MENU_GEOMETRY_INTERNAL_H
#include "t64v_rom_reader.h"
#include "../src/recovered/scene4_original_lookup_record.h"
#include "../src/recovered/scene4_original_resource_eval.h"

/* Read the verified bounded label menu tables through the ROM reader.
 * The extra 16-byte record is the source sentinel. Both menu callers use
 * the same string metrics but apply them to different display fields. */
static inline int t64v_menu_record_metrics(T64VRom *rom, uint32_t address,
    unsigned count, unsigned index, T64VOriginalResourceNonemptyTail *value)
{
    uint8_t table[512], text[128], selectors[128], widths[128];
    T64VOriginalLookupRecord record;
    if (count < 2 || count > 31 || address < 0x80000400U)
        return T64V_ROM_ERR_PARAM;
    size_t length = (count + 1U) * 16U;
    int rc = t64v_rom_read(rom, address - 0x7FFFF400U, table, length);
    if (rc) return rc;
    if (t64v_original_scene4_lookup_record(table, length, index, &record) ||
        !record.selected || record.count != count || record.resource_word < 0x80000400U ||
        record.resource_word > 0x8004E3B0U - sizeof(text))
        return T64V_ROM_ERR_BOUND;
    rc = t64v_rom_read(rom, record.resource_word - 0x7FFFF400U, text, sizeof(text));
    if (rc) return rc;
    rc = t64v_rom_read(rom, 0x47510U, selectors, sizeof(selectors));
    if (rc) return rc;
    rc = t64v_rom_read(rom, 0x47590U, widths, sizeof(widths));
    if (rc) return rc;
    return t64v_original_scene4_resource_eval(text, sizeof(text), selectors, sizeof(selectors),
        widths, sizeof(widths), (uint32_t)(int32_t)record.param4,
        (uint32_t)(int32_t)record.param6, record.param8, value);
}
#endif
