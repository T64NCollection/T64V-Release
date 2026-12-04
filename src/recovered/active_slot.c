#include "active_slot.h"

int32_t t64v_find_other_active_slot(int16_t current_slot,
                                    uint16_t active_mask,
                                    int16_t *slot_at_302,
                                    int16_t *slot_at_306)
{
    int32_t candidate=(int32_t)current_slot + 1;
    int32_t attempts=1;
    for (;;) {
        const uint32_t index=(uint32_t)candidate & UINT32_C(3);
        const uint32_t bit=UINT32_C(1)<<index;
        attempts++;
        if (((uint32_t)active_mask & bit)!=0) {
            *slot_at_302=(int16_t)index;
            *slot_at_306=(int16_t)index;
            return attempts;
        }
        candidate++;
        if (attempts==4) return attempts;
    }
}
