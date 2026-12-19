#ifndef NITRO_OS_INTERRUPT_CHECK_H
#define NITRO_OS_INTERRUPT_CHECK_H

#include "base_types.h"
#include "nitro/hw/memory_map_tcm.h"
#include "nitro/os/os_interrupts.h"

static inline void OS_SetIrqCheckFlag(OSIrqMask intr) {
    *(vu32 *)HW_INTR_CHECK_BUF |= (u32)intr;
}

#endif
