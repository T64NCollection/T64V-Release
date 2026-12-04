#ifndef T64V_BOARD_BUFFERS_INTERNAL_H
#define T64V_BOARD_BUFFERS_INTERNAL_H
#include <stddef.h>
#include <stdint.h>

typedef struct {
    const void *address;
    size_t size;
} T64VBoardBuffer;

static inline int t64v_board_buffers_disjoint(const T64VBoardBuffer *regions, size_t count)
{
    for (size_t i = 0; i < count; ++i) {
        if (!regions[i].size)
            continue;
        uintptr_t a = (uintptr_t)regions[i].address;
        if (!a || regions[i].size > UINTPTR_MAX - a)
            return 0;
        for (size_t j = 0; j < i; ++j) {
            uintptr_t b = (uintptr_t)regions[j].address;
            if (regions[j].size && a < b + regions[j].size && b < a + regions[i].size)
                return 0;
        }
    }
    return 1;
}

#endif
