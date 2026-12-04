/* T64V user ROM directory scanner. Does not alter any files. */
#ifndef T64V_ROM_LOCATOR_H
#define T64V_ROM_LOCATOR_H
#include <stddef.h>
#include "t64v_rom_reader.h"
/* Return 1=exact supported content found, 0=no ROM candidates,
 * -1=candidates found but none compatible, -2=directory scan or arguments invalid.
 * Caller output remains empty for any non-success return when capacity > 0. */
int t64v_rom_find_in_directory(const char *directory, char *out, size_t capacity);
enum { T64V_ROM_LOCATOR_FILE_UNREADABLE = -3 };
/* M367: same filename priority and exact full ROM SHA256 verification,
 * but transfers the ALREADY VERIFIED open reader to the caller.
 * Also returns T64V_ROM_LOCATOR_FILE_UNREADABLE when a candidate could not
 * be inspected, opened or read and no compatible candidate was found.
 * Avoids opening and SHA-checking 8MiB ROM a SECOND time after lookup.
 * Call with a CLOSED or zero-initialized T64VRom; on non-success the
 * reader remains UNMODIFIED and out stays empty. On success caller
 * MUST call t64v_rom_close; no ROM bytes are cached/persisted.
 */
int t64v_rom_open_in_directory(const char *directory,char *out,
    size_t capacity,T64VRom *opened);
/* Same verified-open contract. Progress starts over for each candidate
 * that reaches the SHA pass. A return of 1 confirms the selected ROM. */
int t64v_rom_open_in_directory_with_progress(const char *directory,char *out,
    size_t capacity,T64VRom *opened,T64VRomVerifyProgress progress,void *context);

#endif
