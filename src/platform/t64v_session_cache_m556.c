#include "t64v_session_cache_m556.h"
int t64v_session_cache_m556(T64VRom *rom)
{
    /* Board/create/menu/shape/audio dispatcher table references in
     * the recovered session lie in this original resident interval. */
    return t64v_rom_cache_range(rom,0x40000U,0x10000U);
}
