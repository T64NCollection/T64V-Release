#ifndef T64V_ALTERNATE_RUNTIME_TEXTURE_DL_H
#define T64V_ALTERNATE_RUNTIME_TEXTURE_DL_H
#include <stdint.h>
#include "alternate_runtime_dl_resolver.h"
/* Inspect the original 56-byte, seven-command runtime display-list
 * layout via a caller-owned RAM reader. No pixel/texture payload copy.
 * Does not assume runtime allocations remain at fixed addresses. */
typedef struct {
    uint32_t display_list_pointer;
    uint32_t texture_pointer;
    uint32_t texture_image_command;
    uint32_t tile_command;
    uint32_t tile_size_command;
    uint32_t tile_size_word;
} T64VAlternateRuntimeTextureDL;
int t64v_alternate_runtime_texture_dl(
    uint32_t display_list_pointer, T64VRuntimeRead32 read32,
    void *context, T64VAlternateRuntimeTextureDL *out);
#endif
