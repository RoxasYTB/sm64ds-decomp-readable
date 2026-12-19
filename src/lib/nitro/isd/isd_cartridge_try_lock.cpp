#include "base_types.h"
#include "nitro/os/os_spin_locks.h"

#define ISD_CARTRIDGE_LOCK_ID 0x70
#define ISD_LOCK_FLAG_IRQ  1
#define ISD_LOCK_FLAG_FIQ  2
#define ISD_LOCK_FLAG_TOOK 0x20

namespace InterruptState {
void set_fiq_enabled(bool);
void set_irq_enabled(bool);
}

extern "C" {
extern int DisableIrqGetPrevious(void);
extern int DisableFiqGetPrevious(void);

int Isd_TryLockCartridge(int* out)
{
    int saved_irq = DisableIrqGetPrevious();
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
        int fval = 0;
        if (saved_irq) {
            fval |= ISD_LOCK_FLAG_IRQ;
        }
        if (fiq) {
            fval |= ISD_LOCK_FLAG_FIQ;
        }
        if (took) {
            fval |= ISD_LOCK_FLAG_TOOK;
        }
        *out = fval;
    } else {
        ((void (*)(int))InterruptState::set_fiq_enabled)(fiq);
        ((void (*)(int))InterruptState::set_irq_enabled)(saved_irq);
        *out = 0;
    }
    return locked;
}
}
