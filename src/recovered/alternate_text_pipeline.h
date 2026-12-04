#ifndef T64V_ALTERNATE_TEXT_PIPELINE_H
#define T64V_ALTERNATE_TEXT_PIPELINE_H
#include "alternate_text_commands.h"
#include "alternate_text_layout.h"
/* Compose original 0x8001C630 measurement/placement and
 * 0x8001C728 character display-list generation. The caller supplies
 * all tables and DL texture pointers from the verified original ROM
 * runtime. Pixel rasterization, scaling and Vita backend are separate.
 * Returns 0 on success; negative on bad inputs. Invalid calls leave
 * state/layout untouched and do not invoke the command sink. */
int t64v_alternate_text_pipeline(
    const uint8_t *text, size_t text_size,
    const uint8_t *selectors, size_t selector_size,
    const uint8_t *widths, size_t width_size,
    const uint32_t *texture_lists, size_t texture_count,
    uint32_t x, uint32_t y, uint32_t spacing, uint32_t mode,
    uint32_t rgba, T64VAlternateTextCommandState *state,
    T64VAlternateTextLayout *layout,
    T64VTextCommandSink sink, void *context);
#endif
