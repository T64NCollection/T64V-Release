#ifndef T64V_BOOT_RENDER_M593_H
#define T64V_BOOT_RENDER_M593_H
#include "t64v_boot_image_m592.h"
#include "t64v_boot_resource_init_m591.h"
/* Caller-owned persistent image RAM. Original selector at 800444D8,
 * slot addresses at 800444D0, two payloads and transition scratch.
 * All addresses are virtual guest tokens, not actual host pointers.
 * Heap allocate this state; never put it on the Vita thread stack. */
typedef struct {
    uint32_t selector,slot_address[2],scratch_address;
    uint32_t prior_tile; /* original 800DD500, updated by visual step */
    T64VBootResourceInitM591 transition;
    uint8_t slot[2][T64V_BOOT_IMAGE_BYTES_M592];
    uint8_t scratch[T64V_BOOT_IMAGE_BYTES_M592];
} T64VBootRenderM593;
/* Source render worker 128C4..12960, bounded to M592 images.
 * Caller supplies new resource payload and scratch allocation addresses.
 * Previous slot's storage is replaced (logical release), previous image
 * copied into scratch. Seed, pending, busy, image state publish together.
 * No OS queue scheduling or display-list output is implied. */
int t64v_boot_render_acquire_m593(T64VRom *,T64VBootWorkerM580 *,
    T64VBootRenderM593 *,uint32_t new_payload,uint32_t new_scratch);
#endif
