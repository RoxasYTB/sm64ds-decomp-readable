#include "types.h"
#include "nitro/os/spinLock.h"

#define ISD_CARTRIDGE_LOCK_ID 0x70 /* the lock ID the debugger code locks the cartridge with */
#define ISD_LOCK_FLAG_IRQ  1 /* set when the IRQ state was nonzero before the lock */
#define ISD_LOCK_FLAG_FIQ  2 /* ...and the FIQ state */
#define ISD_LOCK_FLAG_TOOK 0x20 /* this call took the lock itself */

namespace IRQ {
void SetFIQState(bool);
void SetIRQState(bool);
}

extern "C" {
extern int DisableIrqGetPrevious(void);
extern int DisableFiqGetPrevious(void);
/* One try at the cartridge lock, with IRQ and FIQ disabled first (the
 * DisableIrqGetPrevious / DisableFiqGetPrevious entries return the previous states). Returns
 * nonzero if the lock was taken with lock id 0x70, or if the main processor
 * already owns it. On success *out gets the flags Isd_UnlockCartridge restores
 * from: 1 IRQ was on, 2 FIQ was on, 0x20 this call took the lock. On failure
 * the interrupt states are put back and *out is 0. Isd_LockCartridge spins on it.
 * No SDK or MSL function with this body has been found. */
int Isd_TryLockCartridge(int *out) {
    int irq = DisableIrqGetPrevious();
    int fiq = DisableFiqGetPrevious();
    int locked = 0;
    int took = 0;
    if (OS_TryLockCartridge(ISD_CARTRIDGE_LOCK_ID) == 0) {
        took = 1;
        locked = 1;
    } else if (OS_ReadOwnerOfLockCartridge() & OS_MAINP_LOCKED_FLAG) {
        locked = 1;
    }
    if (locked) {
        int f = 0;
        if (irq) {
            f |= ISD_LOCK_FLAG_IRQ;
        }
        if (fiq) {
            f |= ISD_LOCK_FLAG_FIQ;
        }
        if (took) {
            f |= ISD_LOCK_FLAG_TOOK;
        }
        *out = f;
    } else {
        ((void (*)(int))IRQ::SetFIQState)(fiq);
        ((void (*)(int))IRQ::SetIRQState)(irq);
        *out = 0;
    }
    return locked;
}
}
