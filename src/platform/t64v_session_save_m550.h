#ifndef T64V_SESSION_SAVE_M550_H
#define T64V_SESSION_SAVE_M550_H
#include "../../romloader/t64v_result_countdown_m507.h"

/* Native persistence adapter, not N64 EEPROM emulation. The caller
 * supplies an existing dedicated save directory. Two alternating files
 * protect the previous valid generation if a write fails. Each stores
 * the original 392-byte score image plus a version/sequence/CRC envelope.
 * No auto-repair of corrupt user data. No device-specific sync or power
 * loss guarantees. Single writer; caller serializes calls.
 *
 * Defaults: authenticated original ROM only, no file creation.
 * Load: 0 valid, 1 neither file exists, -1 invalid/IO/ambiguous.
 * Store: 0 verified write, -1 failure; caller RAM remains unchanged on
 * failure, but the alternate file may have been partially written.
 * A successful write clears the pending original write request.
 */
int t64v_session_save_defaults_m550(T64VRom *rom,T64VHighscoreSaveM524 *save);
int t64v_session_save_load_m550(const char *directory,T64VHighscoreSaveM524 *save);
int t64v_session_save_store_m550(const char *directory,T64VHighscoreSaveM524 *save);
#endif
