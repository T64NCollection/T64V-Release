#include "t64v_shape5_rom.h"
#include <stddef.h>

/* RDRAM/ROM resident code and data mapping from verified T64V analysis. */
#define T64V_RESIDENT_BIAS UINT32_C(0x7FFFF400)
#define T64V_RESIDENT_FIRST UINT32_C(0x80000400)
#define T64V_RESIDENT_END UINT32_C(0x8004E3B0)
#define T64V_SHAPE_ROOT UINT32_C(0x80045890)

/* The first group is null in original lookup. Valid indices are
 * constrained to the original table sizes (structural lengths only).
 */
static const uint8_t s_normal_variants[6] = {0,2,2,4,7,18};
static const uint8_t s_alternate_variants[6] = {0,1,1,2,7,18};

static int read_virtual(T64VRom *rom, uint32_t address,
                        void *output, size_t count) {
    if(address<T64V_RESIDENT_FIRST ||
       (uint64_t)address+(uint64_t)count>T64V_RESIDENT_END)
        return T64V_ROM_ERR_BOUND;
    return t64v_rom_read(rom,address-T64V_RESIDENT_BIAS,output,count);
}

static int read_pointer(T64VRom *rom, uint32_t address, uint32_t *ptr) {
    uint8_t bytes[4];
    int rc=read_virtual(rom,address,bytes,sizeof(bytes));
    if(rc!=T64V_ROM_OK) return rc;
    *ptr=((uint32_t)bytes[0]<<24)|((uint32_t)bytes[1]<<16)|
         ((uint32_t)bytes[2]<<8)|(uint32_t)bytes[3];
    return T64V_ROM_OK;
}

int t64v_rom_shape5_load(T64VRom *rom, int16_t group,
                         int16_t variant, int32_t orientation_selector,
                         uint8_t alternate_tables, uint8_t output[25]) {
    uint32_t family,variant_table,rotation_table,shape_ptr;
    uint32_t rotation;
    uint32_t mode=alternate_tables!=0;
    int rc;
    if(!rom || !output) return T64V_ROM_ERR_PARAM;
    if(!rom->fully_verified || !rom->file)
        return T64V_ROM_ERR_REVISION;
    if(group<1 || group>5 || variant<0 ||
       (uint32_t)variant>=
       (mode?s_alternate_variants[group]:s_normal_variants[group]))
        return T64V_ROM_ERR_BOUND;

    /* Original MIPS 0x80015790-0x8001579C:
     * SRA + ANDI execute before branch, and MOVE a3,t7 is the
     * BEQ delay slot, so BOTH table paths use (selector>>1)&3.
     * This was verified by directly executing ROM 0x8001578C.
     */
    rotation=((uint32_t)orientation_selector>>1)&3U;

    rc=read_pointer(rom,T64V_SHAPE_ROOT+4U*(uint32_t)group,&family);
    if(rc!=T64V_ROM_OK) return rc;
    rc=read_pointer(rom,family+(mode?8U:4U),&variant_table);
    if(rc!=T64V_ROM_OK) return rc;
    rc=read_pointer(rom,variant_table+4U*(uint32_t)variant,&rotation_table);
    if(rc!=T64V_ROM_OK) return rc;
    rc=read_pointer(rom,rotation_table+4U*rotation,&shape_ptr);
    if(rc!=T64V_ROM_OK) return rc;
    return read_virtual(rom,shape_ptr,output,25U);
}
