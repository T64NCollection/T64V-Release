/* T64V: ROM-backed read-only native resource access. No game data bundled. */
#ifndef T64V_ROM_READER_H
#define T64V_ROM_READER_H
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#define T64V_ROM_SIZE 8388608U
#define T64V_ROM_VERIFY_READ_BYTES (32U * 1024U)
#ifdef T64V_ROM_VERIFY_LARGE_READ
#define T64V_ROM_VERIFY_LARGE_READ_BYTES (256U * 1024U)
#endif
#ifdef T64V_STARTUP_TIMING
typedef struct {
    uint64_t read_us, normalize_us, hash_us;
#ifdef T64V_ROM_VERIFY_LARGE_READ
    uint32_t read_bytes;
#endif
    int valid;
} T64VRomVerifyTiming;
#endif
typedef struct {
    FILE *file;
    uint32_t length;
    uint8_t swap_mask;  /* z64=0, v64=1, n64=3; all reads normalize */
    uint8_t fully_verified; /* only set after whole canonical ROM SHA-256 */
    /* Optional READ-ONLY runtime cache of a user-ROM byte range.
     * Allocated only after exact owner ROM SHA-256 verification.
     * Source/project/VPK never store these temporary ROM bytes.
     */
    uint8_t *cache;
    uint32_t cache_start;
    uint32_t cache_size;
    uint32_t cache_hits;   /* successful full-range RAM read requests */
    uint32_t disk_reads;   /* individual fread calls (not SHA pass) */
#ifdef T64V_STARTUP_TIMING
    T64VRomVerifyTiming verification_timing;
#endif
} T64VRom;
enum {
    T64V_ROM_OK=0, T64V_ROM_ERR_PARAM=-1, T64V_ROM_ERR_OPEN=-2,
    T64V_ROM_ERR_SIZE=-3, T64V_ROM_ERR_FORMAT=-4,
    T64V_ROM_ERR_REVISION=-5, T64V_ROM_ERR_IO=-6,
    T64V_ROM_ERR_BOUND=-7, T64V_ROM_ERR_MEMORY=-8
};
int t64v_rom_open(T64VRom *rom, const char *path);
/* Synchronous notification for each SHA pass, starting at zero and
 * counting canonical bytes hashed. Only the open result verifies the ROM. */
typedef void (*T64VRomVerifyProgress)(void *context, uint32_t bytes_hashed);
int t64v_rom_open_with_progress(T64VRom *rom, const char *path,
    T64VRomVerifyProgress progress, void *context);
int t64v_rom_verify_full(T64VRom *rom);
int t64v_rom_read(T64VRom *rom, uint32_t offset, void *dst, size_t len);
/* Reads normalized bytes into private scratch that may be modified on error. */
int t64v_rom_read_staged(T64VRom *rom, uint32_t offset, void *dst, size_t len);
/* Optional single contiguous normalized owner-ROM RAM-only cache.
 * At most 64 KiB, only for an already fully verified ROM. No cache
 * is retained across closing/reopening the user-owned ROM. Reads
 * outside the cached range still use original read-only file path.
 * Cache allocation failure leaves uncached original behavior intact.
 */
int t64v_rom_cache_range(T64VRom *rom,uint32_t offset,size_t length);
void t64v_rom_close(T64VRom *rom);
const char *t64v_rom_error(int code);
#endif
