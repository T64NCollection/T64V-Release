#ifndef T64V_PIECE_STEP_INTERNAL_H
#define T64V_PIECE_STEP_INTERNAL_H
#include "t64v_rom_reader.h"
/* Prevalidated staged board/event only; caller must roll back on failure. */
int t64v_rom_piece_step_internal(T64VRom *rom,uint8_t *board,int32_t arg,uint32_t *event);
#endif
