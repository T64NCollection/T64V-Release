#ifndef T64V_SESSION_CACHE_M556_H
#define T64V_SESSION_CACHE_M556_H
#include "../../romloader/t64v_rom_reader.h"
/* Optional 64 KiB normalized resident-data cache, owner ROM only.
 * Enable once after authentication and before session ticks.
 * A different existing cache is refused; no file or ROM mutation.
 * Cache misses still use the original verified reader. */
int t64v_session_cache_m556(T64VRom *rom);
#endif
