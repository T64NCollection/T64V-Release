#include "alternate_text_pipeline.h"
int t64v_alternate_text_pipeline(
    const uint8_t *text, size_t text_size,
    const uint8_t *selectors, size_t selector_size,
    const uint8_t *widths, size_t width_size,
    const uint32_t *texture_lists, size_t texture_count,
    uint32_t x, uint32_t y, uint32_t spacing, uint32_t mode,
    uint32_t rgba, T64VAlternateTextCommandState *state,
    T64VAlternateTextLayout *layout,
    T64VTextCommandSink sink, void *context)
{
    T64VAlternateTextCommandState staged;
    T64VAlternateTextLayout measured;
    int rc;
    if (state == 0 || layout == 0 || sink == 0) return -1;
    rc = t64v_alternate_text_layout(text,text_size,
        selectors,selector_size,widths,width_size,
        x,y,spacing,mode,&measured);
    if (rc != 0) return rc;
    staged = *state;
    staged.x_quarters = measured.start_x_quarters;
    rc = t64v_alternate_text_commands(text,text_size,
        selectors,selector_size,widths,width_size,
        texture_lists,texture_count,measured.spacing_quarters,
        measured.bottom_y_quarters,measured.top_y_quarters,
        rgba,&staged,sink,context);
    if (rc != 0) return rc;
    *state = staged;
    *layout = measured;
    return 0;
}
