#ifndef NITRO_OS_INTERRUPT_VBLANK_H
#define NITRO_OS_INTERRUPT_VBLANK_H

#include "types.h"
#include "nitro/hw/mmap_shared.h"

static inline vu32 OS_GetVBlankCount(void) {
    return *(vu32 *)HW_VBLANK_COUNT_BUF;
}

#endif
