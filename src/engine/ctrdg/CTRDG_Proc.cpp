//cpp
/* The cartridge library's ARM7 handshake (the Nitro SDK's ctrdg_proc.c),
 * arm9 .text.
 *
 * CTRDG_Init brings up the CTRDG PXI channel, then CTRDGi_InitModuleInfo reads the
 * cartridge's module information with CTRDGi_CallbackForInitModuleInfo as
 * the FIFO callback, and CTRDGi_PulledOutCallback is left in place to catch the ARM7's
 * "cartridge pulled out" message.
 *
 * File and order: pret's pokediamond, built against a later SDK, has this
 * file as CTRDG_proc.s with CTRDGi_CallbackForSetPhi,
 * CTRDG_TerminateForPulledOut, CTRDGi_PulledOutCallback,
 * CTRDGi_CallbackForInitModuleInfo, CTRDGi_InitModuleInfo and CTRDG_Init in
 * that address order. This run has the same functions in the same order,
 * without CTRDGi_CallbackForSetPhi. Its .bss is pret's in pret's order with
 * the two words only the newer code uses (CallbackForSetPhi's flag and
 * PulledOutCallback's isOnTerminate) taken out: the InitModuleInfo flag
 * (sCtrdgModuleInfoInitialized), the CTRDG_Init flag (sCtrdgInitialized), the pulled-out hook
 * (CTRDG_UserCallback), then the header copy (sCtrdgHeader). mwccarm emits a
 * file's bodies in reverse, so the source below runs from CTRDG_Init down.
 *
 * Names: CTRDGi_CallbackForInitModuleInfo and CTRDG_Init are pret's
 * statement for statement. The other three are this SDK's older versions of
 * the functions at the same places in pret's order; an SDK function keeps
 * its name across versions, and each comment says what differs.
 */
#include "nitro/os/cache.h"
#include "nitro/os/interrupt.h"
#include "nitro/ctrdg/ctrdg_common.h"
#include "nitro/pxi/fifo.h"
#include "nitro/pxi/init.h"
#include "nitro/mi/memory.h"
#include "nitro/os/system.h"
#include "nitro/hw/registers.h"
#include "nitro/hw/mmap_global.h"
#include "nitro/mi/dma.h"

#define CTRDG_EXMEMCNT_BIT15      0x8000 /* REG_EXMEMCNT bit 15: saved and cleared while the header tail is read, then restored */
#define CTRDG_HEADER_TAIL_OFFSET  0x80   /* the last 0x40 bytes of the 0xc0-byte cartridge header */
#define CTRDG_HEADER_TAIL_SIZE    0x40
#define CTRDG_BIOS_LOGO_ADDR      0xffff0020 /* the Nintendo logo copy in the ARM9 BIOS */
#define CTRDG_LOGO_SIZE           0x9c
#define CTRDG_NUM_EX_LSI_ID       3      /* bytes of exLsiID */
#define CTRDG_PXI_COMMAND_MASK    0x3f   /* the command is the low 6 bits of the PXI word */
#define CTRDG_PXI_CMD_INIT_MODULE_INFO 1 /* command: the module info was stored */
#define CTRDG_PXI_CMD_PULLED_OUT  0x11   /* ARM7 to ARM9: the cartridge was pulled out */
#define CTRDG_PXI_CMD_TERMINATE   2      /* ARM9 to ARM7: stop after a pull-out */

/* NitroSDK's inline IME helpers (os/common/interrupt.h): each returns the
 * previous master enable. File-local because an inline body in a shared
 * header renumbers every includer's @NNN symbols. */
static inline int OS_EnableIrq(void) {
    u16 prep = REG_IME;
    REG_IME = 1;
    return prep;
}

static inline int OS_RestoreIrq(int enable) {
    u16 prep = REG_IME;
    REG_IME = (u16)enable;
    return prep;
}

typedef int BOOL;
#define FALSE 0
#define NULL 0

extern "C" {

extern void SVC_WaitByLoop(int n);

extern CTRDGWork CTRDGi_Work;
extern int sCtrdgModuleInfoInitialized;         /* CTRDGi_InitModuleInfo's done flag */
extern int sCtrdgInitialized;         /* CTRDG_Init's done flag */
extern int (*CTRDG_UserCallback)(int); /* the hook CTRDGi_PulledOutCallback asks before stopping */
/* The copy of the CTRDGHeader at 0x08000000; the DMA in CTRDGi_InitModuleInfo
 * fills its last 0x40 bytes (+0x80) from the cartridge, and the BIOS logo goes
 * into nintendoLogo. */
extern CTRDGHeader sCtrdgHeader;

void CTRDGi_InitModuleInfo(void);
void CTRDGi_CallbackForInitModuleInfo(PXIFifoTag tag, u32 data, BOOL err);
void CTRDGi_PulledOutCallback(PXIFifoTag tag, u32 data, BOOL err);
void CTRDG_TerminateForPulledOut(void);

void CTRDG_Init(void) {
    if (sCtrdgInitialized)
        return;
    sCtrdgInitialized = 1;
    CTRDGi_InitCommon();
    PXI_Init();
    while (!PXI_IsCallbackReady(PXI_FIFO_TAG_CTRDG, PXI_PROC_ARM7))
        ;
    PXI_SetFifoRecvCallback(PXI_FIFO_TAG_CTRDG, CTRDGi_CallbackForInitModuleInfo);
    CTRDGi_InitModuleInfo();
    PXI_SetFifoRecvCallback(PXI_FIFO_TAG_CTRDG, NULL);
    PXI_SetFifoRecvCallback(PXI_FIFO_TAG_CTRDG, CTRDGi_PulledOutCallback);
    CTRDG_UserCallback = 0;
}

/* Older than pret's CTRDGi_InitModuleInfo: copy the cartridge's module ID, the
 * three extended LSI IDs, the maker and game codes into the shared module
 * information (CTRDGi_GetModuleInfoAddr()) and hand the header copy to the ARM7. It reads
 * the header's last 0x40 bytes with MI_DmaCopy16, and has none of
 * pret's checks of HW_IS_CTRDG_EXIST or of CTRDG_IsExisting. */
void CTRDGi_InitModuleInfo(void) {
    int sp[4]; // two lock records of two words each: sp for the lock, sp + 2 for the access cycle
    OSIrqMask lastIrq;
    int flag;
    int lastIme;
    int i;
    u32 data;

    if (sCtrdgModuleInfoInitialized != 0)
        return;
    sCtrdgModuleInfoInitialized = 1;
    if (!(REG_PAUSE & REG_OS_PAUSE_CHK_MASK))
        return;
    lastIrq = OS_SetIrqMask(OS_IE_SPFIFO_RECV);
    lastIme = OS_EnableIrq();
    CTRDGi_LockByProcessor(CTRDGi_Work.lockID, sp);
    flag = ((int)REG_EXMEMCNT & CTRDG_EXMEMCNT_BIT15) >> 15;
    CTRDGi_ChangeLatestAccessCycle(sp + 2); // the second record of sp
    REG_EXMEMCNT &= ~CTRDG_EXMEMCNT_BIT15;
    MI_DmaCopy16(0, (void *)(HW_CTRDG_ROM + CTRDG_HEADER_TAIL_OFFSET), (void *)((char *)&sCtrdgHeader + CTRDG_HEADER_TAIL_OFFSET), CTRDG_HEADER_TAIL_SIZE);
    REG_EXMEMCNT = (REG_EXMEMCNT & ~CTRDG_EXMEMCNT_BIT15) | (flag << 15);
    CTRDGi_RestoreAccessCycle(sp + 2); // the second record of sp
    CTRDGi_UnlockByProcessor(CTRDGi_Work.lockID, sp);
    {
        CTRDGModuleInfo *cip = CTRDGi_GetModuleInfoAddr();
        CTRDGHeader *chd = &sCtrdgHeader;
        cip->moduleID = chd->moduleID;
        for (i = 0; i < CTRDG_NUM_EX_LSI_ID; i++)
            cip->exLsiID[i] = chd->exLsiID[i];
        cip->makerCode = chd->makerCode;
        cip->gameCode = chd->gameCode;
    }
    MI_CpuCopy32((int *)CTRDG_BIOS_LOGO_ADDR, sCtrdgHeader.nintendoLogo, CTRDG_LOGO_SIZE);
    DC_FlushAll();
    data = (((unsigned int)&sCtrdgHeader + 0xfe000000) >> 5) << 6 | 1; // the header copy's main-memory offset (address - 0x02000000) in 32-byte units, shifted past the 6-bit command, with command 1
    CTRDGi_SendtoPxi(data);
    if (CTRDGi_Work.subpState != 1) {
        do {
            SVC_WaitByLoop(1);
        } while (CTRDGi_Work.subpState != 1);
    }
    (void)OS_RestoreIrq(lastIme);
    (void)OS_SetIrqMask(lastIrq);
}

void CTRDGi_CallbackForInitModuleInfo(PXIFifoTag tag, u32 data, BOOL err) {
    if ((data & CTRDG_PXI_COMMAND_MASK) == 1) {
        CTRDGi_Work.subpState = 1;
        return;
    }
    OS_Terminate();
}

/* Older than pret's CTRDGi_PulledOutCallback: on the ARM7's pulled-out message
 * (command 0x11) ask the hook CTRDG_UserCallback, and stop if it returns nonzero.
 * It has no isOnTerminate flag, so it does not remember having asked. */
void CTRDGi_PulledOutCallback(PXIFifoTag tag, u32 data, BOOL err) {
    if ((data & CTRDG_PXI_COMMAND_MASK) == CTRDG_PXI_CMD_PULLED_OUT) {
        int r = 0;
        if (CTRDG_UserCallback)
            r = CTRDG_UserCallback(0);
        if (r == 0)
            return;
        CTRDG_TerminateForPulledOut();
    } else {
        OS_Terminate();
    }
}

/* Older than pret's CTRDG_TerminateForPulledOut: send command 2 on the CTRDG
 * FIFO and stop. The send is inlined here (retried until it succeeds)
 * where pret's calls CTRDGi_SendtoPxi. */
void CTRDG_TerminateForPulledOut(void) {
    while (PXI_SendWordByFifo(PXI_FIFO_TAG_CTRDG, CTRDG_PXI_CMD_TERMINATE, FALSE) != PXI_FIFO_SUCCESS)
        ;
    OS_Terminate();
}
}
