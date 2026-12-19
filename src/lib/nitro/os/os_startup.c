#include "nitro/os/os_spin_locks.h"
#include "nitro/os/os_threads.h"
#include "nitro/os/os_system_reset.h"
#include "nitro/pxi/pxi_setup.h"
#include "nitro/os/os_interrupts.h"
#include "nitro/spi/spi_power.h"

#define MI_WRAM_ARM7_ALL 3

extern void OS_InitArena(void);
extern void OS_InitArenaEx(void);
extern void OS_InitException(void);
extern void MI_SetWramBank(int count);
extern void OS_InitVAlarm(void);
extern void CTRDG_Init(void);
extern void CARD_Init(void);

void OS_Init(void)
{
    OS_InitArena();
    PXI_Init();
    OS_InitLock();
    OS_InitArenaEx();
    OS_InitIrqTable();
    OS_InitException();
    MI_SetWramBank(MI_WRAM_ARM7_ALL);
    OS_InitVAlarm();
    OS_InitThread();
    OS_InitReset();
    CTRDG_Init();
    CARD_Init();
    PM_Init();
}
