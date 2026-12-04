#ifndef T64V_AUDIO_QUEUE_M489_H
#define T64V_AUDIO_QUEUE_M489_H
#include "t64v_board_confirm_m487.h"
#define T64V_M489_NODES 16U
typedef struct {
    uint32_t address,next,previous,delay;
    uint8_t message[16];
} T64VAudioQueueNodeM489;
typedef struct {
    uint32_t cp0_status,mi_mask,global_mask;
    uint32_t owner,free_head,pending_head,node_count;
    T64VAudioQueueNodeM489 nodes[T64V_M489_NODES];
    uint8_t message[16]; /* actual caller stack message, including live padding */
} T64VAudioQueueM489;
typedef struct {
    uint32_t stop_pc,inserted,irq_saved,irq_return,mi_commands[2],return_sp;
} T64VAudioQueueReportM489;
/* Original queue and caller continuation for confirmation's delay=0.
 * Virtual interrupt state only; no host interrupt, hardware or audio
 * playback action. Stops at new-resource helper or common tail. */
int t64v_rom_audio_queue_m489(T64VRom *rom,T64VOriginalSetupStateM468 *setup,
    T64VOriginalUpdateHandlerEntry *entry,const T64VBoardConfirmM487 *confirm,
    T64VAudioQueueM489 *queue,T64VAudioQueueReportM489 *out);
int t64v_rom_pause_queue_m528(T64VRom *rom,T64VAudioQueueM489 *queue,
    uint32_t parent_sp,uint32_t queue_sp,T64VAudioQueueReportM489 *out);
#endif
