#include "base_types.h"
#include "nitro/os/os_cpu_mode.h"
#include "nitro/os/os_system_reset.h"
#include "nitro/pxi/pxi_fifo_queue.h"
#include "nitro/pxi/pxi_setup.h"

typedef int BOOL;
#define FALSE 0

#define OS_PXI_COMMAND_MASK 0x00007f00
#define OS_PXI_COMMAND_SHIFT 8
#define OS_PXI_COMMAND_RESET 0x10

extern u16 OSi_IsInitReset;
extern vu16 OSi_IsResetOccurred;

void OSi_CommonCallback(PXIFifoTag tag, u32 payload, BOOL err);

void OS_InitReset(void)
{
    if (OSi_IsInitReset != 0)
        return;
    OSi_IsInitReset = 1;
    PXI_Init();
    while (!PXI_IsCallbackReady(PXI_FIFO_TAG_OS, PXI_PROC_ARM7))
        ;
    PXI_SetFifoRecvCallback(PXI_FIFO_TAG_OS, OSi_CommonCallback);
}

void OSi_CommonCallback(PXIFifoTag tag, u32 payload, BOOL err)
{
    u16 command = (u16)((payload & OS_PXI_COMMAND_MASK) >> OS_PXI_COMMAND_SHIFT);
    if (command == OS_PXI_COMMAND_RESET) {
        OSi_IsResetOccurred = 1;
        return;
    }
    OS_Terminate();
}

void OSi_SendToPxi(u16 payload)
{
    while (PXI_SendWordByFifo(PXI_FIFO_TAG_OS, (u32)payload << 8, FALSE))
        ;
}
