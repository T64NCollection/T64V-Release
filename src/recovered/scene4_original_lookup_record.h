#ifndef T64V_SCENE4_ORIGINAL_LOOKUP_RECORD_H
#define T64V_SCENE4_ORIGINAL_LOOKUP_RECORD_H
#include <stdint.h>
#include <stddef.h>
/* Original N64 0x80022214 pre-call resource-table selection.
 * Records are 16 bytes in BIG-ENDIAN N64 layout; first word zero marks
 * end. Original source sets error flags for index >= count, but
 * still reaches the external leaf; this safe host API rejects it. Original source only probes a fixed count, but this safe host API
 * also bounds the buffer. Valid selection supplies four arguments to
 * external 0x8001C89C, NOT that callee's outputs. */
typedef struct {
    uint32_t resource_word;
    int16_t param4,param6;
    uint32_t param8;
    uint32_t count;
    uint32_t error_word;
    uint32_t zero_word;
    int selected;
} T64VOriginalLookupRecord;
int t64v_original_scene4_lookup_record(const uint8_t *table,
    size_t bytes,uint32_t index,T64VOriginalLookupRecord *result);
#endif
