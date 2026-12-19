//cpp
/* Cartridge-slot common code (the Nitro SDK's ctrdg_common.c),
 * arm9 .text.
 *
 * pret/pokediamond's NitroSDK CTRDG_common.c has these seven functions in this
 * order, with the same bodies: CTRDGi_InitCommon, CTRDG_IsExisting,
 * CTRDGi_ChangeLatestAccessCycle, CTRDGi_RestoreAccessCycle,
 * CTRDGi_LockByProcessor, CTRDGi_UnlockByProcessor, CTRDGi_SendtoPxi. The
 * rest of that file (the CTRDG_IsAgbCartridge family, CTRDG_IsPulledOut, the
 * CTRDG_CpuCopy and CTRDG_Read routines, CTRDG_Enable) is not in this ROM.
 *
 * mwccarm defers C bodies and emits them in reverse, so the ROM runs
 * bottom-up: CTRDGi_SendtoPxi, CTRDGi_InitCommon.
 *
 * The lock-info and access-cycle records are int arrays; see
 * nitro/ctrdg/ctrdg_common.h.
 */
#include "types.h"
#include "nitro/os/system.h"
#include "nitro/ctrdg/ctrdg_common.h"
#include "nitro/os/spinLock.h"
#include "nitro/hw/registers.h"
#include "nitro/pxi/fifo.h"

#define CTRDG_MODULE_ID_NONE 0xffff /* no cartridge module id */

#define CTRDG_EXMEMCNT_ROM1ST_MASK 0xc  /* REG_EXMEMCNT bits 2-3: the cartridge ROM first-access timing; 3 is the slowest */
#define CTRDG_EXMEMCNT_ROM2ND_MASK 0x10 /* REG_EXMEMCNT bit 4: the ROM second-access timing */

#define FALSE 0

extern "C" {

// local extern: no header declares these yet.
extern void SVC_CpuSet(void *src, void *dst, u32 ctrl); // SVC_CpuClear
/* SVC_CpuSet's control word: the unit count in the low bits, then how to copy. */
#define SVC_CPU_SET_SRC_FIX 0x01000000 /* fill: the source address does not advance */
#define SVC_CPU_SET_32BIT   0x04000000 /* words, not halfwords */
extern void SVC_WaitByLoop(int count);

extern CTRDGWork CTRDGi_Work;


void CTRDGi_InitCommon(void) {
    u32 local = 0;
    SVC_CpuSet(&local, &CTRDGi_Work, SVC_CPU_SET_SRC_FIX | SVC_CPU_SET_32BIT | sizeof(CTRDGi_Work) / 4);
    CTRDGi_Work.lockID = (u16)OS_GetLockID();
}

int CTRDG_IsExisting(void) {
    int lockInfo[2];
    int cycle[2];
    int ret = 1;
    CTRDGModuleInfo *cip = CTRDGi_GetModuleInfoAddr();
    CTRDGHeader *chp = (CTRDGHeader *)HW_CTRDG_ROM;

    if (cip->moduleID == CTRDG_MODULE_ID_NONE)
        return 0;
    if (cip->detectPullOut == 1)
        return 0;

    CTRDGi_LockByProcessor(CTRDGi_Work.lockID, lockInfo);
    CTRDGi_ChangeLatestAccessCycle(cycle);

    if ((chp->isRomCode == CTRDG_IS_ROM_CODE && cip->moduleID != chp->moduleID) ||
        (chp->isRomCode != CTRDG_IS_ROM_CODE && cip->moduleID != *CTRDGi_GetModuleIDImageAddr()) ||
        (cip->gameCode != chp->gameCode && cip->isAgbCartridge)) {
        ret = 0;
        cip->detectPullOut = 1;
    }

    CTRDGi_RestoreAccessCycle(cycle);
    CTRDGi_UnlockByProcessor(CTRDGi_Work.lockID, lockInfo);
    return ret;
}

void CTRDGi_ChangeLatestAccessCycle(int *cycle) {
    cycle[0] = (REG_EXMEMCNT & CTRDG_EXMEMCNT_ROM1ST_MASK) >> 2;
    cycle[1] = (REG_EXMEMCNT & CTRDG_EXMEMCNT_ROM2ND_MASK) >> 4;
    REG_EXMEMCNT = (REG_EXMEMCNT & ~CTRDG_EXMEMCNT_ROM1ST_MASK) | CTRDG_EXMEMCNT_ROM1ST_MASK;
    REG_EXMEMCNT = REG_EXMEMCNT & ~CTRDG_EXMEMCNT_ROM2ND_MASK;
}

void CTRDGi_RestoreAccessCycle(int *cycle) {
    REG_EXMEMCNT = (cycle[0] << 2) | (REG_EXMEMCNT & ~CTRDG_EXMEMCNT_ROM1ST_MASK);
    REG_EXMEMCNT = (cycle[1] << 4) | (REG_EXMEMCNT & ~CTRDG_EXMEMCNT_ROM2ND_MASK);
}

void CTRDGi_LockByProcessor(u16 lockID, int *info) {
    for (;;) {
        info[1] = OS_DisableInterrupts();
        info[0] = OS_ReadOwnerOfLockCartridge() & OS_MAINP_LOCKED_FLAG;
        if (info[0] != 0)
            return;
        if (OS_TryLockCartridge(lockID) == 0)
            return;
        OS_RestoreInterrupts((OSIntrMode)info[1]);
        SVC_WaitByLoop(1);
    }
}

void CTRDGi_UnlockByProcessor(u16 lockID, int *info) {
    if (info[0] == 0)
        OS_UnLockCartridge(lockID);
    OS_RestoreInterrupts((OSIntrMode)info[1]);
}

void CTRDGi_SendtoPxi(u32 data) {
    while (PXI_SendWordByFifo(PXI_FIFO_TAG_CTRDG, data, FALSE) != PXI_FIFO_SUCCESS) {
        SVC_WaitByLoop(1);
    }
}
}
