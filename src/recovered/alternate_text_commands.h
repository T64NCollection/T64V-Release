#ifndef T64V_ALTERNATE_TEXT_COMMANDS_H
#define T64V_ALTERNATE_TEXT_COMMANDS_H
#include <stddef.h>
#include <stdint.h>
typedef struct {
    uint32_t cursor, x_quarters, color_pending, last_selector;
} T64VAlternateTextCommandState;
typedef void (*T64VTextCommandSink)(void *context, uint32_t address,
                                   uint32_t word0, uint32_t word1);
/* Original C728..C864. Caller supplies layout and decoded runtime DL pointers.
 * Drawing lookup uses the raw byte, unlike the measurement pass.
 * Preflight validates all spans/terminator before any command or state change.
 * Return 0 success, -1 invalid argument/table, -2 missing terminator.
 * All inputs/state must remain immutable during callbacks; state must not
 * alias inputs. Sink is required, even for an empty string. No Vita backend.
 * Empty text is a native wrapper no-op for original outer zero gate. */
int t64v_alternate_text_commands(const uint8_t *text, size_t text_size,
    const uint8_t *selectors, size_t selector_size,
    const uint8_t *widths, size_t width_size,
    const uint32_t *texture_lists, size_t texture_count,
    uint32_t spacing_quarters, uint32_t bottom_y, uint32_t top_y,
    uint32_t rgba, T64VAlternateTextCommandState *state,
    T64VTextCommandSink sink, void *context);
#endif
