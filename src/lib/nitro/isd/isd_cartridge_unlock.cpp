#include "base_types.h"
#include "nitro/os/os_spin_locks.h"

#define ISD_CARTRIDGE_LOCK_ID 0x70
#define ISD_LOCK_FLAG_TOOK    0x20

namespace InterruptState {
void set_fiq_enabled(bool);
void set_irq_enabled(bool);
}

extern "C" void Isd_UnlockCartridge(u32 flags)
{
    if (flags & ISD_LOCK_FLAG_TOOK) {
        OS_UnLockCartridge(ISD_CARTRIDGE_LOCK_ID);
    }
    ((void (*)(int))InterruptState::set_fiq_enabled)(flags & 2);
    ((void (*)(int))InterruptState::set_irq_enabled)(flags & 1);
}
