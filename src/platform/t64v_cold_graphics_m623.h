#ifndef T64V_COLD_GRAPHICS_M623_H
#define T64V_COLD_GRAPHICS_M623_H
#include "t64v_cold_session_m613.h"
#include "../../romloader/t64v_boot_context_m615.h"
#include "../../romloader/t64v_boot_tables_m617.h"
#include "../../romloader/t64v_boot_context_c_m618.h"
#include "../../romloader/t64v_boot_context_b_m619.h"
#include "../../romloader/t64v_boot_icons_m620.h"
#include "../../romloader/t64v_boot_overlay_m621.h"
#include "../../romloader/t64v_boot_context_tail_m622.h"
/* Native virtual allocation policy, not recovery of original heap allocator.
 * All resident spans are disjoint. Startup-only released resources share the
 * later image-transition scratch span; no resident allocation overlaps it.
 * Caller supplies RNG, controller descriptors, initial worker and workspace
 * contents, and unwritten indexed-arena bytes. */
typedef struct {
    T64VBootWorkerM580 worker;
    uint32_t first_random,node_random[4],prepare_control,audio_count;
    T64VBoardCreateLayoutM474 layout;
    const uint8_t *workspace_initial[2];
    const uint8_t *indexed_initial;
} T64VColdGraphicsInputM623;
typedef struct {
    T64VBootContextPlanM615 a;
    uint32_t texture_guest[184];
    T64VBootAtlasPlanM617 atlas;
    T64VBootContextBPlanM619 b;
    T64VBootIconsPlanM620 icons;
    T64VBootOverlayPlanM621 overlay;
    T64VBootContextTailPlanM622 tail;
    T64VBootContextCPlanM618 c;
    uint32_t guest_end,scratch_guest,hook_mask;
    T64VBootContextAM615 a_data;
    T64VBootTablesM617 textures;
    T64VBootAtlasM617 atlas_data;
    T64VBootContextBM619 b_data;
    T64VBootIconsM620 icons_data;
    T64VBootOverlayM621 overlay_data;
    T64VBootContextTailM622 tail_data;
    T64VBootContextCM618 c_data;
    T64VColdSessionM613 session;
} T64VColdGraphicsM623;
/* Complete A/B/C graphics constructors run in the original init hook order.
 * Output owns all storage and contains no borrowed host pointers.
 * Use heap/static allocation. Optional save directory read-only on init. */
int t64v_cold_graphics_init_m623(T64VRom *,const T64VColdGraphicsInputM623 *,const char *,T64VColdGraphicsM623 *);
#endif
