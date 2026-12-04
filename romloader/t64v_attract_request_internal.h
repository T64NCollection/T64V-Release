#ifndef T64V_ATTRACT_REQUEST_INTERNAL_H
#define T64V_ATTRACT_REQUEST_INTERNAL_H
#include "t64v_rom_reader.h"
#include "../src/recovered/marked_rows.h"

/* Original 0x8001D2C4 is shared by the idle title and mode handlers. */
static inline int t64v_rom_request_attract_m714(T64VRom *rom,uint8_t scene[360],uint32_t *resource)
{
    uint8_t word[4];
    int rc=t64v_rom_read(rom,0x8004228cU-0x7ffff400U,word,sizeof word);
    if(rc)return rc;
    t64v_write_be16(scene+8,30);
    t64v_write_be16(scene+24,12);
    *resource=t64v_read_be32(word);
    return 0;
}
#endif
