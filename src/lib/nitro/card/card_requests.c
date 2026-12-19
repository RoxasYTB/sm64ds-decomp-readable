#include "base_types.h"
#include "nitro/os/os_cache_ops.h"
#include "nitro/os/os_cpu_mode.h"
#include "nitro/card/card_core.h"
#include "nitro/pxi/pxi_fifo_queue.h"

#define CARD_PXI_POLL_CYCLES 100

#define TRUE 1

static inline void CARDi_SendPxi(u32 data)
{
    while (PXI_SendWordByFifo(PXI_FIFO_TAG_FS, data, TRUE) < 0)
        ;
}

int CARDi_Request(CARDiCommon* p, int req_type, int retry_count)
{
    if ((p->flag & CARD_STAT_INIT_CMD) == 0) {
        p->flag |= CARD_STAT_INIT_CMD;
        while (!PXI_IsCallbackReady(PXI_FIFO_TAG_FS, PXI_PROC_ARM7)) {
            OS_SpinWait(CARD_PXI_POLL_CYCLES);
        }

        (void)CARDi_Request(p, CARD_REQ_INIT, 1);
    }

    DC_FlushRange(p->cmd, sizeof(*p->cmd));
    DC_WaitWriteBufferEmpty();

    do {
        p->command = req_type;
        p->flag |= CARD_STAT_REQ;
        CARDi_SendPxi((u32)req_type);

        switch (req_type) {
            case CARD_REQ_INIT:
                CARDi_SendPxi((u32)p->cmd);
                break;
        }
        {
            OSIntrMode bak_psr = OS_DisableInterrupts();
            while ((p->flag & CARD_STAT_REQ) != 0) {
                OS_SleepThread(0);
            }
            (void)OS_RestoreInterrupts(bak_psr);
        }
    } while ((p->cmd->result == CARD_RESULT_TIMEOUT) && (--retry_count > 0));

    return (p->cmd->result == CARD_RESULT_SUCCESS);
}
