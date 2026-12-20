#include "nitro/os/os_cache_ops.h"
#include "nitro/os/os_interrupts.h"
#include "nitro/ctrdg/cartridge_core.h"
#include "nitro/pxi/pxi_fifo_queue.h"
#include "nitro/pxi/pxi_setup.h"
#include "nitro/mi/mi_memory_ops.h"
#include "nitro/os/os_cpu_mode.h"
#include "nitro/hw/io_registers.h"
#include "nitro/hw/memory_map.h"
#include "nitro/mi/mi_dma_transfer.h"

#define CTRDG_EXMEMCNT_MAIN_MEM_PRIORITY      0x8000
#define CTRDG_HEADER_TAIL_OFFSET  0x80
#define CTRDG_HEADER_TAIL_SIZE    0x40
#define CTRDG_BIOS_LOGO_ADDR      0xffff0020
#define CTRDG_LOGO_SIZE           0x9c
#define CTRDG_NUM_EX_LSI_ID       3
#define CTRDG_PXI_COMMAND_MASK    0x3f
#define CTRDG_PXI_CMD_INIT_MODULE_INFO 1
#define CTRDG_PXI_CMD_PULLED_OUT  0x11
#define CTRDG_PXI_CMD_TERMINATE   2

static inline int OS_EnableIrq(void)
{
    u16 saved_ime = REG_IME;
    REG_IME = 1;
    return saved_ime;
}

static inline int OS_RestoreIrq(int enable)
{
    u16 saved_ime = REG_IME;
    REG_IME = (u16)enable;
    return saved_ime;
}

typedef int BOOL;
#define FALSE 0
#define NULL 0

extern void SVC_WaitByLoop(int count);

extern CTRDGWork CTRDGi_Work;
extern int sCtrdgModuleInfoInitialized;
extern int sCtrdgInitialized;
extern int (*CTRDG_UserCallback)(int);

extern CTRDGHeader sCtrdgHeader;

void CTRDGi_InitModuleInfo(void);
void CTRDGi_CallbackForInitModuleInfo(PXIFifoTag tag, u32 data, BOOL err);
void CTRDGi_PulledOutCallback(PXIFifoTag tag, u32 data, BOOL err);
void CTRDG_TerminateForPulledOut(void);

void CTRDG_Init(void)
{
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

void CTRDGi_InitModuleInfo(void)
{
    int sp[4];
    OSIrqMask last_irq;
    int flag;
    int last_ime;
    int i;
    u32 data;

    if (sCtrdgModuleInfoInitialized != 0)
        return;
    sCtrdgModuleInfoInitialized = 1;
    if (!(REG_PAUSE & REG_OS_PAUSE_CHK_MASK))
        return;
    last_irq = OS_SetIrqMask(OS_IE_SPFIFO_RECV);
    last_ime = OS_EnableIrq();
    CTRDGi_LockByProcessor(CTRDGi_Work.lockID, sp);
    flag = ((int)REG_EXMEMCNT & CTRDG_EXMEMCNT_MAIN_MEM_PRIORITY) >> 15;
    CTRDGi_ChangeLatestAccessCycle(sp + 2);
    REG_EXMEMCNT &= ~CTRDG_EXMEMCNT_MAIN_MEM_PRIORITY;
    MI_DmaCopy16(
            0,
            (void*)(HW_CTRDG_ROM + CTRDG_HEADER_TAIL_OFFSET),
            (void*)((char*)&sCtrdgHeader + CTRDG_HEADER_TAIL_OFFSET),
            CTRDG_HEADER_TAIL_SIZE
    );
    REG_EXMEMCNT = (REG_EXMEMCNT & ~CTRDG_EXMEMCNT_MAIN_MEM_PRIORITY) | (flag << 15);
    CTRDGi_RestoreAccessCycle(sp + 2);
    CTRDGi_UnlockByProcessor(CTRDGi_Work.lockID, sp);
    {
        CTRDGModuleInfo* cip = CTRDGi_GetModuleInfoAddr();
        CTRDGHeader* chd = &sCtrdgHeader;
        cip->moduleID = chd->moduleID;
        for (i = 0; i < CTRDG_NUM_EX_LSI_ID; i++)
            cip->exLsiID[i] = chd->exLsiID[i];
        cip->makerCode = chd->makerCode;
        cip->gameCode = chd->gameCode;
    }
    MI_CpuCopy32((int*)CTRDG_BIOS_LOGO_ADDR, sCtrdgHeader.nintendoLogo, CTRDG_LOGO_SIZE);
    DC_FlushAll();
    data = (((unsigned int)&sCtrdgHeader + 0xfe000000) >> 5) << 6 | 1;
    CTRDGi_SendtoPxi(data);
    if (CTRDGi_Work.subpState != 1) {
        do {
            SVC_WaitByLoop(1);
        } while (CTRDGi_Work.subpState != 1);
    }
    (void)OS_RestoreIrq(last_ime);
    (void)OS_SetIrqMask(last_irq);
}

void CTRDGi_CallbackForInitModuleInfo(PXIFifoTag tag, u32 data, BOOL err)
{
    if ((data & CTRDG_PXI_COMMAND_MASK) == 1) {
        CTRDGi_Work.subpState = 1;
        return;
    }
    OS_Terminate();
}

void CTRDGi_PulledOutCallback(PXIFifoTag tag, u32 data, BOOL err)
{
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

void CTRDG_TerminateForPulledOut(void)
{
    while (PXI_SendWordByFifo(PXI_FIFO_TAG_CTRDG, CTRDG_PXI_CMD_TERMINATE, FALSE) != PXI_FIFO_SUCCESS)
        ;
    OS_Terminate();
}
