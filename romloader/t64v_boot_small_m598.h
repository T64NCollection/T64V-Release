#ifndef T64V_BOOT_SMALL_M598_H
#define T64V_BOOT_SMALL_M598_H
#include "t64v_boot_image_m592.h"
/* Original type1 title-image decoder. Runtime ROM tables and six
 * transform blocks per 16x16 macroblock. No cached/distributed pixels.
 * Only the 93 authenticated title handle entries are admitted. */
int t64v_rom_boot_small_m598(T64VRom *,uint32_t handle,
    uint8_t pixels[T64V_BOOT_IMAGE_BYTES_M592]);
/* Bounded source transform and color helpers for independent tests.
 * Input matrix and coefficients are source float words in host order. */
int t64v_boot_small_transform_m598(const float matrix[64],const float coeff[64],int16_t out[64]);
int t64v_boot_small_color_m598(const int16_t planes[384],const uint32_t dither[16],uint8_t out[512]);
/* 372 nonzero original gameplay resource handles; zero terminators rejected. */
int t64v_rom_game_image_m608(T64VRom *,uint32_t,uint8_t [T64V_BOOT_IMAGE_BYTES_M592]);
/* For private staging buffers only. A failed decode may leave partial pixels. */
int t64v_rom_decode_staged_game_image_m863(T64VRom *, uint32_t,
    uint8_t [T64V_BOOT_IMAGE_BYTES_M592]);
#ifdef T64V_CODEC_REUSE_M928
/* Offline-only caller-owned parsed-table context. No ROM/file/cache
 * pointer is retained. Every prepared decode still reads the source
 * table bytes; reuse requires a complete exact byte match. The caller
 * owns the context, serializes access and must not alias its storage.
 * Pixels have the existing private staged-output contract. */
typedef struct T64VCodecM928 T64VCodecM928;
T64VCodecM928 *t64v_codec_create_m928(void);
void t64v_codec_destroy_m928(T64VCodecM928 *);
int t64v_rom_decode_prepared_m928(T64VCodecM928 *,T64VRom *,uint32_t,
    uint8_t [T64V_BOOT_IMAGE_BYTES_M592]);
#endif
#ifdef T64V_PROFILE_DECODE_M922
/* Offline measurement only. Clock is side-effect-free except for its
 * own clock state, uses a fixed unit and UINT64_MAX indicates failure.
 * A successful staged decode with a failed/backward clock leaves the
 * receipt unchanged. Decode errors also leave the receipt unchanged;
 * pixels have the existing private staged-buffer contract. */
enum {
    M922_LOAD, M922_TABLES, M922_COEFFICIENTS, M922_DC, M922_COLUMN,
    M922_GENERAL, M922_COLOR, M922_FINISH, M922_PHASES
};
typedef uint64_t (*T64VDecodeClockM922)(void);
typedef struct {
    uint64_t ticks[M922_PHASES], total;
    uint32_t count[M922_PHASES], stamps;
} T64VDecodeProfileM922;
int t64v_rom_decode_profile_m922(T64VRom *,uint32_t,
    uint8_t [T64V_BOOT_IMAGE_BYTES_M592],T64VDecodeClockM922,T64VDecodeProfileM922 *);
#endif
/* Experimental offline-only resumable decode. Not linked into the
 * default launcher. A job owns its stream, tables and image; no ROM
 * pointer survives begin. Caller must establish source identity and
 * preserve original delivery order before any future integration. */
#ifdef T64V_INCREMENTAL_IMAGE_M896
typedef struct T64VImageJobM896 T64VImageJobM896;
/* Set *job to NULL before begin; failure leaves it unchanged. */
int t64v_image_job_begin_m896(T64VRom *, uint32_t, T64VImageJobM896 **job);
/* 0 pending, 1 complete, negative on invalid budget or failed decode.
 * Each call processes at most budget macroblocks (1..300). */
int t64v_image_job_step_m896(T64VImageJobM896 *, unsigned budget);
unsigned t64v_image_job_progress_m896(const T64VImageJobM896 *);
/* Copy only a complete matching image; failure preserves output. */
int t64v_image_job_copy_m896(const T64VImageJobM896 *, uint32_t,
    uint8_t pixels[T64V_BOOT_IMAGE_BYTES_M592]);
void t64v_image_job_destroy_m896(T64VImageJobM896 *);
#ifdef T64V_SPLIT_START_M901
/* Offline split-start prototype. A loader owns an unpublished decoder
 * job, with one authenticated source/reader lifetime. Caller MUST
 * change generation at every ROM reopen, including address reuse.
 * No concurrent ROM access. No time bound on allocation or reads.
 * Begin locates the stream and allocates private buffers; no stream or
 * codec read. Advance loads at most 4096 stream bytes OR the tables.
 * Ready transfers an independent M896 job with no surviving ROM
 * pointer. Failure poisons the loader; destroy releases all storage. */
typedef struct T64VImageLoadM901 T64VImageLoadM901;
enum { T64V_LOAD_STREAM_M901=0, T64V_LOAD_TABLES_M901=1,
       T64V_LOAD_READY_M901=2, T64V_LOAD_FAILED_M901=3 };
int t64v_image_load_begin_m901(T64VRom *, uint64_t generation, uint32_t handle,
    T64VImageLoadM901 **);
int t64v_image_load_phase_m901(const T64VImageLoadM901 *);
/* Return 0 pending, 1 ready, negative on invalid input or read failure. */
int t64v_image_load_advance_m901(T64VImageLoadM901 *, T64VRom *, uint64_t generation);
/* Transfer ownership once; premature or aliased output is rejected. */
int t64v_image_load_take_m901(T64VImageLoadM901 *, T64VImageJobM896 **);
void t64v_image_load_destroy_m901(T64VImageLoadM901 *);
#endif
#endif
#endif
