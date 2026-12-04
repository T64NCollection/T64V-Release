#ifndef T64V_MENU_SURFACE_UPLOAD_M442_H
#define T64V_MENU_SURFACE_UPLOAD_M442_H
#include <stddef.h>
#include <stdint.h>
/* M442: linear source CPU 0xAABBGGRR -> Vita A8B8G8R8 texture bytes.
 * Valid on little-endian ARM and tested x86: memory bytes R,G,B,A.
 * The source is 320x240. Destination stride is bytes; source stride is pixels.
 * No heap, ROM, GXM or host-specific API. All parameter checks run
 * before copying any row; invalid inputs leave target byte-exact.
 * Caller must wait for GPU to finish sampling before calling this.
 */
#define T64V_M442_SOURCE_W 320U
#define T64V_M442_SOURCE_H 240U
int t64v_menu_surface_upload_m442(
    void *texture_pixels,size_t dst_bytes,size_t dst_row_bytes,
    const uint32_t *source_rgba,size_t source_pixels,
    size_t source_row_pixels,unsigned width,unsigned height);
#ifdef T64V_UPLOAD_MEASURE_M917
/* Same bounds contract; requested 0/1; actual written only on success
 * and disjoint from both complete declared image spans. */
int t64v_menu_surface_upload_measured_m917(void *,size_t,size_t,const uint32_t *,size_t,size_t,unsigned,unsigned,unsigned,uint32_t *);
#endif
#if defined(T64V_BULK_UPLOAD_M914) && defined(T64V_TEST_BULK_UPLOAD_M914)
/* Test-only successful-path counts; absent from device builds. */
void t64v_test_upload_counts_m914(unsigned out[2]);
#endif
#endif
