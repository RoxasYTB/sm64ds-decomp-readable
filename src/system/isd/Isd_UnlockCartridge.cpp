#include "types.h"
#include "nitro/os/spinLock.h"

#define ISD_CARTRIDGE_LOCK_ID 0x70 /* the lock ID Isd_TryLockCartridge took */
#define ISD_LOCK_FLAG_TOOK    0x20 /* the lock was taken by the matching Isd_TryLockCartridge */

namespace IRQ {
void SetFIQState(bool);
void SetIRQState(bool);
}

/* flags & 2 is 0 or 2. A bool parameter would turn 2 into 1, so the call
   goes through an int function pointer. The bl still targets SetFIQState. */
extern "C" void Isd_UnlockCartridge(u32 flags) {
    if (flags & ISD_LOCK_FLAG_TOOK) {
        OS_UnLockCartridge(ISD_CARTRIDGE_LOCK_ID);
    }
    ((void (*)(int))IRQ::SetFIQState)(flags & 2);
    ((void (*)(int))IRQ::SetIRQState)(flags & 1);
}