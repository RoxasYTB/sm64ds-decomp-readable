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

int CARDi_Request(CARDiCommon* cursor, int req_type, int retry_count)
{
    if ((cursor->flag & CARD_STAT_INIT_CMD) == 0) {
        cursor->flag |= CARD_STAT_INIT_CMD;
        while (!PXI_IsCallbackReady(PXI_FIFO_TAG_FS, PXI_PROC_ARM7)) {
            OS_SpinWait(CARD_PXI_POLL_CYCLES);
        }

        (void)CARDi_Request(cursor, CARD_REQ_INIT, 1);
    }

    DC_FlushRange(cursor->cmd, sizeof(*cursor->cmd));
    DC_WaitWriteBufferEmpty();

    do {
        cursor->command = req_type;
        cursor->flag |= CARD_STAT_REQ;
        CARDi_SendPxi((u32)req_type);

        switch (req_type) {
            case CARD_REQ_INIT:
                CARDi_SendPxi((u32)cursor->cmd);
                break;
        }
        {
            OSIntrMode saved_psr = OS_DisableInterrupts();
            while ((cursor->flag & CARD_STAT_REQ) != 0) {
                OS_SleepThread(0);
            }
            (void)OS_RestoreInterrupts(saved_psr);
        }
    } while ((cursor->cmd->result == CARD_RESULT_TIMEOUT) && (--retry_count > 0));

    return (cursor->cmd->result == CARD_RESULT_SUCCESS);
}
