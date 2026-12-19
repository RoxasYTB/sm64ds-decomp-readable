#ifndef NITRO_OS_INTERRUPT_VBLANK_H
#define NITRO_OS_INTERRUPT_VBLANK_H

#include "base_types.h"
#include "nitro/hw/memory_map_shared.h"

static inline vu32 OS_GetVBlankCount(void) {
    return *(vu32 *)HW_VBLANK_COUNT_BUF;
}

#endif
