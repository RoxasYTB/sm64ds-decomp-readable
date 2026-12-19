#ifndef NITRO_PAD_PAD_H
#define NITRO_PAD_PAD_H

#include "types.h"
#include "nitro/hw/mmap_shared.h"

#define reg_PAD_KEYINPUT (*(vu16 *)0x04000130)

#include "nitro/pad/pad_keys.h"

static inline u16 PAD_Read(void) {
    return (u16)(((reg_PAD_KEYINPUT | *(vu16 *)HW_BUTTON_XY_BUF) ^
                  (PAD_PLUS_KEY_MASK | PAD_BUTTON_MASK)) &
                 (PAD_PLUS_KEY_MASK | PAD_BUTTON_MASK));
}

static inline int PAD_DetectFold(void) {
    return (int)((*(vu16 *)HW_BUTTON_XY_BUF & PAD_DETECT_FOLD_MASK) >> 15);
}

#endif
