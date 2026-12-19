#ifndef NITRO_PAD_PAD_H
#define NITRO_PAD_PAD_H

/*
 * NitroSDK's key bits (nitro/pad/common/pad.h). The game's PadData words
 * (include/private/controller_input.h) carry them in the SDK's layout, so
 * a key test reads as the SDK names.
 *
 * PAD_Read and PAD_DetectFold are the SDK's own inlines: the keys come from
 * KEYINPUT for A..L and from the ARM7's copy of RCNT (button_XY in the
 * system work) for X, Y, the debug button and the hinge.
 */

#include "types.h"
#include "nitro/hw/mmap_shared.h"

/* nitro/hw/ARM9/ioreg_PAD.h */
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

#endif /* NITRO_PAD_PAD_H */
