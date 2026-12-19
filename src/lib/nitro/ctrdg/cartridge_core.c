#include "base_types.h"
#include "nitro/os/os_cpu_mode.h"
#include "nitro/ctrdg/cartridge_core.h"
#include "nitro/os/os_spin_locks.h"
#include "nitro/hw/io_registers.h"
#include "nitro/pxi/pxi_fifo_queue.h"

#define CTRDG_MODULE_ID_NONE 0xffff

#define CTRDG_EXMEMCNT_ROM1ST_MASK 0xc
#define CTRDG_EXMEMCNT_ROM2ND_MASK 0x10

#define FALSE 0

extern void SVC_CpuSet(void* src, void* dst, u32 ctrl);
#define SVC_CPU_SET_SRC_FIX 0x01000000
#define SVC_CPU_SET_32BIT   0x04000000
extern void SVC_WaitByLoop(int count);

extern CTRDGWork CTRDGi_Work;

void CTRDGi_InitCommon(void)
{
    u32 local = 0;
    SVC_CpuSet(&local, &CTRDGi_Work, SVC_CPU_SET_SRC_FIX | SVC_CPU_SET_32BIT | sizeof(CTRDGi_Work) / 4);
    CTRDGi_Work.lockID = (u16)OS_GetLockID();
}

int CTRDG_IsExisting(void)
{
    int lock_info[2];
    int cycle[2];
    int ret = 1;
    CTRDGModuleInfo* cip = CTRDGi_GetModuleInfoAddr();
    CTRDGHeader* chp = (CTRDGHeader*)HW_CTRDG_ROM;

    if (cip->moduleID == CTRDG_MODULE_ID_NONE)
        return 0;
    if (cip->detectPullOut == 1)
        return 0;

    CTRDGi_LockByProcessor(CTRDGi_Work.lockID, lock_info);
    CTRDGi_ChangeLatestAccessCycle(cycle);

    if ((chp->isRomCode == CTRDG_IS_ROM_CODE && cip->moduleID != chp->moduleID)
        || (chp->isRomCode != CTRDG_IS_ROM_CODE && cip->moduleID != *CTRDGi_GetModuleIDImageAddr())
        || (cip->gameCode != chp->gameCode && cip->isAgbCartridge)) {
        ret = 0;
        cip->detectPullOut = 1;
    }

    CTRDGi_RestoreAccessCycle(cycle);
    CTRDGi_UnlockByProcessor(CTRDGi_Work.lockID, lock_info);
    return ret;
}

void CTRDGi_ChangeLatestAccessCycle(int* cycle)
{
    cycle[0] = (REG_EXMEMCNT & CTRDG_EXMEMCNT_ROM1ST_MASK) >> 2;
    cycle[1] = (REG_EXMEMCNT & CTRDG_EXMEMCNT_ROM2ND_MASK) >> 4;
    REG_EXMEMCNT = (REG_EXMEMCNT & ~CTRDG_EXMEMCNT_ROM1ST_MASK) | CTRDG_EXMEMCNT_ROM1ST_MASK;
    REG_EXMEMCNT = REG_EXMEMCNT & ~CTRDG_EXMEMCNT_ROM2ND_MASK;
}

void CTRDGi_RestoreAccessCycle(int* cycle)
{
    REG_EXMEMCNT = (cycle[0] << 2) | (REG_EXMEMCNT & ~CTRDG_EXMEMCNT_ROM1ST_MASK);
    REG_EXMEMCNT = (cycle[1] << 4) | (REG_EXMEMCNT & ~CTRDG_EXMEMCNT_ROM2ND_MASK);
}

void CTRDGi_LockByProcessor(u16 lockID, int* details)
{
    for (;;) {
        details[1] = OS_DisableInterrupts();
        details[0] = OS_ReadOwnerOfLockCartridge() & OS_MAINP_LOCKED_FLAG;
        if (details[0] != 0)
            return;
        if (OS_TryLockCartridge(lockID) == 0)
            return;
        OS_RestoreInterrupts((OSIntrMode)details[1]);
        SVC_WaitByLoop(1);
    }
}

void CTRDGi_UnlockByProcessor(u16 lockID, int* details)
{
    if (details[0] == 0)
        OS_UnLockCartridge(lockID);
    OS_RestoreInterrupts((OSIntrMode)details[1]);
}

void CTRDGi_SendtoPxi(u32 data)
{
    while (PXI_SendWordByFifo(PXI_FIFO_TAG_CTRDG, data, FALSE) != PXI_FIFO_SUCCESS) {
        SVC_WaitByLoop(1);
    }
}
