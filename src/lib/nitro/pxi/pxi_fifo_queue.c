#include "base_types.h"
#include "nitro/hw/memory_map.h"
#include "nitro/os/os_interrupts.h"
#include "nitro/os/os_cpu_mode.h"
#include "nitro/os/os_shared_work.h"
#include "nitro/pxi/pxi_fifo_queue.h"

#define PXI_INTF_RECV_MASK 15
#define PXI_INTF_SEND_SHIFT 8
#define PXI_SYNC_STABLE_READS 4
#define PXI_SYNC_TIMEOUT 1000

typedef int BOOL;
#define TRUE 1
#define FALSE 0
#define NULL 0

#define PXI_PROC_ARM PXI_PROC_ARM9

#define REG_PXI_INTF_OFFSET 0x180
#define REG_PXI_INTF_ADDR (HW_REG_BASE + REG_PXI_INTF_OFFSET)
#define reg_pxi_intf (*(vu16 *)REG_PXI_INTF_ADDR)

#define REG_PXI_FIFO_CNT_OFFSET 0x184
#define REG_PXI_FIFO_CNT_ADDR (HW_REG_BASE + REG_PXI_FIFO_CNT_OFFSET)
#define reg_pxi_fifo_cnt (*(vu16 *)REG_PXI_FIFO_CNT_ADDR)

#define REG_PXI_SEND_FIFO_OFFSET 0x188
#define REG_PXI_SEND_FIFO_ADDR (HW_REG_BASE + REG_PXI_SEND_FIFO_OFFSET)
#define reg_pxi_send_fifo (*(vu32 *)REG_PXI_SEND_FIFO_ADDR)

#define REG_PXI_RECV_FIFO_OFFSET 0x100000
#define REG_PXI_RECV_FIFO_ADDR (HW_REG_BASE + REG_PXI_RECV_FIFO_OFFSET)
#define reg_pxi_recv_fifo (*(vu32 *)REG_PXI_RECV_FIFO_ADDR)

#define REG_PXI_FIFO_CNT_E_MASK 0x8000
#define REG_PXI_FIFO_CNT_ERR_MASK 0x4000
#define REG_PXI_FIFO_CNT_RECV_RI_MASK 0x0400
#define REG_PXI_FIFO_CNT_RECV_EMP_MASK 0x0100
#define REG_PXI_FIFO_CNT_SEND_CL_MASK 0x0008
#define REG_PXI_FIFO_CNT_SEND_FULL_MASK 0x0002

static u16 fifo_control_init = 0;
static PXIFifoCallback s_fifo_recv_callbacks[PXI_MAX_FIFO_TAG];

static inline PXIFifoStatus PXIi_GetFromFifo(u32* data_buf);
static inline PXIFifoStatus PXIi_SetToFifo(u32 data);

void PXI_InitFifo(void)
{
    int i;
    OSIntrMode enabled;
    OSSystemWork* p = OS_GetSystemWork();

    enabled = OS_DisableInterrupts();

    if (!fifo_control_init) {
        fifo_control_init = TRUE;

        p->pxiHandleChecker[PXI_PROC_ARM] = 0UL;

        for (i = 0; i < PXI_MAX_FIFO_TAG; i++) {
            s_fifo_recv_callbacks[i] = NULL;
        }

        OS_SetIrqFunction(OS_IE_SPFIFO_RECV, PXIi_HandlerRecvFifoNotEmpty);
        OS_EnableIrqMask(OS_IE_SPFIFO_RECV);

        reg_pxi_fifo_cnt
                = (REG_PXI_FIFO_CNT_SEND_CL_MASK | REG_PXI_FIFO_CNT_RECV_RI_MASK | REG_PXI_FIFO_CNT_E_MASK
                   | REG_PXI_FIFO_CNT_ERR_MASK);

        {
            int timeout;
            s32 c;

            for (i = 0;; i++) {
                c = reg_pxi_intf & PXI_INTF_RECV_MASK;
                reg_pxi_intf = (c << PXI_INTF_SEND_SHIFT);

                if (c == 0 && i > PXI_SYNC_STABLE_READS) {
                    break;
                }

                for (timeout = PXI_SYNC_TIMEOUT; (reg_pxi_intf & PXI_INTF_RECV_MASK) == c; timeout--) {
                    if (timeout == 0) {
                        i = 0;
                        break;
                    }
                }
            }
        }
    }
    OS_RestoreInterrupts(enabled);
}

void PXI_SetFifoRecvCallback(int fifotag, PXIFifoCallback callback)
{
    OSIntrMode enabled;
    OSSystemWork* p = OS_GetSystemWork();

    enabled = OS_DisableInterrupts();

    s_fifo_recv_callbacks[fifotag] = callback;
    if (callback) {
        p->pxiHandleChecker[PXI_PROC_ARM] |= (1UL << fifotag);
    } else {
        p->pxiHandleChecker[PXI_PROC_ARM] &= ~(1UL << fifotag);
    }
    OS_RestoreInterrupts(enabled);
}

BOOL PXI_IsCallbackReady(int fifotag, PXIProc proc)
{
    OSSystemWork* p = OS_GetSystemWork();
    return (p->pxiHandleChecker[proc] & (1UL << fifotag)) ? TRUE : FALSE;
}

int PXI_SendWordByFifo(int fifotag, u32 data, BOOL err)
{
    PXIFifoMessage fifo_msg;

    fifo_msg.e.tag = fifotag;
    fifo_msg.e.err = err;
    fifo_msg.e.data = data;

    return PXIi_SetToFifo(fifo_msg.raw);
}

static inline PXIFifoStatus PXIi_SetToFifo(u32 data)
{
    OSIntrMode enabled;

    if (reg_pxi_fifo_cnt & REG_PXI_FIFO_CNT_ERR_MASK) {
        reg_pxi_fifo_cnt |= (REG_PXI_FIFO_CNT_E_MASK | REG_PXI_FIFO_CNT_ERR_MASK);
        return PXI_FIFO_FAIL_SEND_ERR;
    }

    enabled = OS_DisableInterrupts();
    if (reg_pxi_fifo_cnt & REG_PXI_FIFO_CNT_SEND_FULL_MASK) {
        OS_RestoreInterrupts(enabled);
        return PXI_FIFO_FAIL_SEND_FULL;
    }

    reg_pxi_send_fifo = data;
    OS_RestoreInterrupts(enabled);
    return PXI_FIFO_SUCCESS;
}

static inline PXIFifoStatus PXIi_GetFromFifo(u32* data_buf)
{
    OSIntrMode enabled;

    if (reg_pxi_fifo_cnt & REG_PXI_FIFO_CNT_ERR_MASK) {
        reg_pxi_fifo_cnt |= (REG_PXI_FIFO_CNT_E_MASK | REG_PXI_FIFO_CNT_ERR_MASK);
        return PXI_FIFO_FAIL_RECV_ERR;
    }

    enabled = OS_DisableInterrupts();
    if (reg_pxi_fifo_cnt & REG_PXI_FIFO_CNT_RECV_EMP_MASK) {
        OS_RestoreInterrupts(enabled);
        return PXI_FIFO_FAIL_RECV_EMPTY;
    }

    *data_buf = reg_pxi_recv_fifo;
    OS_RestoreInterrupts(enabled);

    return PXI_FIFO_SUCCESS;
}

void PXIi_HandlerRecvFifoNotEmpty(void)
{
    PXIFifoMessage fifo_msg;
    PXIFifoStatus fifo_status;
    PXIFifoTag tag;

    while (1) {
        fifo_status = PXIi_GetFromFifo(&fifo_msg.raw);

        if (fifo_status == PXI_FIFO_FAIL_RECV_EMPTY)
            break;

        if (fifo_status == PXI_FIFO_FAIL_RECV_ERR)
            continue;

        tag = fifo_msg.e.tag;

        if (tag) {
            if (s_fifo_recv_callbacks[tag]) {
                (s_fifo_recv_callbacks[tag])(tag, fifo_msg.e.data, fifo_msg.e.err);
            } else {
                if (fifo_msg.e.err) {
                } else {
                    fifo_msg.e.err = TRUE;
                    PXIi_SetToFifo(fifo_msg.raw);
                }
            }
        }
    }
}
