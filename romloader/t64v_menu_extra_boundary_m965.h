#ifndef T64V_MENU_EXTRA_BOUNDARY_M965_H
#define T64V_MENU_EXTRA_BOUNDARY_M965_H
#include "t64v_effect_menu_boundary_m958.h"
#include <stddef.h>
#define T64V_MENU_EXTRA_MASK_M965 UINT32_C(0x4040)
typedef struct { uint32_t offset,count,value; } T64VMenuSettingM965;
typedef struct {
    uint32_t stage,mode,choice,joined,flags;
    T64VMenuSettingM965 setting[4];
} T64VMenuExtraSnapshotM965;
typedef struct {
    T64VEffectMenuBoundaryM958 boundary;
    T64VMenuExtraSnapshotM965 before,after;
    uint32_t input_flags,branch;
} T64VMenuExtraBoundaryM965;
/* Actual selected original record offsets, not a guessed setting index. */
int t64v_menu_extra_snapshot_m965(const uint8_t *,size_t,uint32_t,T64VMenuExtraSnapshotM965 *);
/* Only observed committed settings changes and explicit back-navigation.
 * In particular a timed-out menu is not an explicit cancellation. */
int t64v_menu_extra_boundary_m965(const T64VMenuExtraBoundaryM965 *,uint32_t *);
#endif
