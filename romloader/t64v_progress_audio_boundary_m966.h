#ifndef T64V_PROGRESS_AUDIO_BOUNDARY_M966_H
#define T64V_PROGRESS_AUDIO_BOUNDARY_M966_H
#include <stddef.h>
#include <stdint.h>
#define T64V_PROGRESS_EXTRA_MASK_M966 UINT32_C(0x1080)
#define T64V_SINGLE_AUDIO_MASK_M966 UINT32_C(0x109f)
typedef struct {
    uint32_t state,pc,players,phase,roster,boards,dead,pause,choice,current,history;
    int32_t category,type,board_state,progress,base,enabled,progress_current,pending,timer,
            lines,stage,pieces,pending_rows;
} T64VProgressSnapshotM966;
typedef struct {
    T64VProgressSnapshotM966 before,after;
    uint32_t from_pc,next_pc,branch,mask,completed,muted;
} T64VProgressBoundaryM966;
/* Only actual ordinary single-player A/C phase5 continuing ticks. */
int t64v_progress_scope_m966(const T64VProgressSnapshotM966 *);
int t64v_progress_audio_boundary_m966(const T64VProgressBoundaryM966 *,uint32_t *);
#endif
