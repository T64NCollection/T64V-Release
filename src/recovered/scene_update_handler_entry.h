#ifndef T64V_ORIGINAL_UPDATE_HANDLER_ENTRY_H
#define T64V_ORIGINAL_UPDATE_HANDLER_ENTRY_H
#include "scene_update_parent_prefix.h"
#include <stdint.h>
/* M114: scene5/7/9 ORIGINAL handler0x80020114 LUI scene address,
 * original JAL0x80020118->UPDATE0x800150C0, original scene A0
 * delay 0x8002011C, real first nested update JAL0x80013A90,
 * and real 12-way owner-ROM-backed JR table dispatch.
 * Source execution STOPS at 12-case destination or original source
 * out-of-range0x80015558, not a full UPDATE or worker. */
typedef struct {
    T64VOriginalSceneUpdateParentPrefix parent;
    uint32_t source_handler_old_s0;
    uint32_t source_handler_entry_sp;
    uint32_t source_handler_caller_ra;
    uint32_t source_handler_jal_saved_ra;
    uint32_t source_handler_saved_old_s0;
    uint32_t source_parent_sp_after_alloc;
    uint32_t source_parent_live_s0;
    uint32_t source_stop_pc;
} T64VOriginalUpdateHandlerEntry;
int t64v_original_update_handler_entry(T64VOriginalUpdateHandlerEntry *s);
#endif
