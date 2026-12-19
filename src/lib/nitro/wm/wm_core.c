#include "base_types.h"
#include "nitro/mi/mi_dma_transfer.h"
#include "nitro/mi/mi_memory_ops.h"
#include "nitro/os/os_cache_ops.h"
#include "nitro/os/os_message_queue.h"
#include "nitro/os/os_cpu_mode.h"
#include "nitro/os/os_shared_work.h"
#include "nitro/pxi/pxi_fifo_queue.h"
#include "nitro/pxi/pxi_setup.h"
#include "nitro/wm/wm_functions.h"
#include "nitro/wm/wm_internal_views.h"

#define WM_BUF_ALIGN_MASK 0x01f
#define WM_ARG_WORD_BYTES 4
#define WM_SEQNO_INIT     0xffff

typedef int BOOL;
#define FALSE 0
#define NULL 0

#define WM_BUF_MSG_NUM 10
#define WM_ARM9WM_BUF_SIZE 0x600
#define WM_ARM7WM_BUF_SIZE 0x100
#define WM_STATUS_BUF_SIZE 0xa00
#define WM_FIFO_BUF_SIZE 0x100
#define WM_SYSTEM_BUF_SIZE \
    (WM_ARM9WM_BUF_SIZE + WM_ARM7WM_BUF_SIZE + WM_STATUS_BUF_SIZE + WM_FIFO_BUF_SIZE + WM_FIFO_BUF_SIZE)
#define WM_SIZE_MACADDR 6
#define MI_DMA_MAX_NUM 3

#define WM_EXCEPTION_CB_MASK 0x0001

typedef struct WMPortSendCallback {
    u16 apiid;
    u16 errcode;
    u8 reserved[0x10];
    WMCallbackFunc callback;
} WMPortSendCallback;

typedef struct WMStartParentCallback {
    u16 apiid;
    u16 errcode;
    u16 wlCmdID;
    u16 wlResult;
    u16 state;
    u8 macAddress[WM_SIZE_MACADDR];
    u16 aid;
} WMStartParentCallback;

static u16 wmInitialized;
static WMArm9Buf *wm9buf;
static OSMessageQueue bufMsgQ;
static OSMessage bufMsg[WM_BUF_MSG_NUM];
static u32 fifoBuf[WM_BUF_MSG_NUM][WM_FIFO_BUF_SIZE / sizeof(u32)] __attribute__((aligned(32)));

static void WmReceiveFifo(PXIFifoTag tag, u32 fifo_buf_adr, BOOL err);
static void WmClearFifoRecvFlag(void);

WMErrCode WM_Init(void *wmSysBuf, u16 dmaNo) {
    if (wmInitialized)
        return WM_ERRCODE_ILLEGAL_STATE;
    wmInitialized = 1;

    if (wmSysBuf == NULL) {
        wmInitialized = 0;
        return WM_ERRCODE_INVALID_PARAM;
    }
    if (dmaNo > MI_DMA_MAX_NUM) {
        wmInitialized = 0;
        return WM_ERRCODE_INVALID_PARAM;
    }
    if ((u32)wmSysBuf & WM_BUF_ALIGN_MASK) {
        wmInitialized = 0;
        return WM_ERRCODE_INVALID_PARAM;
    }

    PXI_Init();
    if (!PXI_IsCallbackReady(PXI_FIFO_TAG_WM, PXI_PROC_ARM7)) {
        wmInitialized = 0;
        return WM_ERRCODE_WM_DISABLE;
    }

    DC_InvalidateRange(wmSysBuf, WM_SYSTEM_BUF_SIZE);
    MI_DmaClear32(dmaNo, wmSysBuf, WM_SYSTEM_BUF_SIZE);

    wm9buf = wmSysBuf;
    wm9buf->WM7 = (void *)((u32)wm9buf + WM_ARM9WM_BUF_SIZE);
    wm9buf->status = (WMStatus *)((u32)(wm9buf->WM7) + WM_ARM7WM_BUF_SIZE);
    wm9buf->fifo9to7 = (void *)((u32)(wm9buf->status) + WM_STATUS_BUF_SIZE);
    wm9buf->fifo7to9 = (void *)((u32)(wm9buf->fifo9to7) + WM_FIFO_BUF_SIZE);

    WmClearFifoRecvFlag();
    wm9buf->dmaNo = dmaNo;
    wm9buf->initCleared = 0;

    {
        s32 i;
        for (i = 0; i < WM_NUM_OF_PORT; i++)
            (void)WM_SetPortCallback(i, NULL, NULL);
    }

    OS_InitMessageQueue(&bufMsgQ, bufMsg, WM_BUF_MSG_NUM);
    {
        s32 i;
        for (i = 0; i < WM_BUF_MSG_NUM; i++)
            (void)OS_SendMessage(&bufMsgQ, fifoBuf[i], OS_MESSAGE_BLOCK);
    }

    PXI_SetFifoRecvCallback(PXI_FIFO_TAG_WM, WmReceiveFifo);
    return WM_ERRCODE_SUCCESS;
}

WMErrCode WM_Finish(void) {
    WMErrCode result;

    result = WMi_CheckInitialized();
    if (result != WM_ERRCODE_SUCCESS)
        return WM_ERRCODE_ILLEGAL_STATE;

    result = WM_CheckStateEx(1, WM_STATE_READY);
    if (result != WM_ERRCODE_SUCCESS)
        return result;

    WmClearFifoRecvFlag();
    PXI_SetFifoRecvCallback(PXI_FIFO_TAG_WM, NULL);
    wm9buf = 0;
    wmInitialized = 0;

    return WM_ERRCODE_SUCCESS;
}

void WM_SetCallbackTable(WMApiid id, WMCallbackFunc callback) {
    wm9buf->callbackTable[id] = callback;
}

WMErrCode WM_SendCommand(WMApiid id, u16 paramNum, ...) {
    u32 *tmpAddr;
    char *vlist;
    s32 i;
    int result;

    (void)OS_ReceiveMessage(&bufMsgQ, (OSMessage *)&tmpAddr, OS_MESSAGE_BLOCK);

    if (paramNum == 0) {
        DC_StoreRange(wm9buf->fifo9to7, WM_FIFO_BUF_SIZE);
        DC_InvalidateRange(tmpAddr, WM_FIFO_BUF_SIZE);
        MI_DmaCopy32(wm9buf->dmaNo, wm9buf->fifo9to7, tmpAddr, WM_FIFO_BUF_SIZE);
    }

    *(u16 *)tmpAddr = (u16)id;
    vlist = (char *)(((u32)&paramNum) & ~(WM_ARG_WORD_BYTES - 1)) + WM_ARG_WORD_BYTES;
    for (i = 0; i < paramNum; i++)
        *(tmpAddr + i + 1) = *(u32 *)((vlist += WM_ARG_WORD_BYTES) - WM_ARG_WORD_BYTES);

    DC_StoreRange(tmpAddr, WM_FIFO_BUF_SIZE);
    result = PXI_SendWordByFifo(PXI_FIFO_TAG_WM, (u32)tmpAddr, FALSE);
    (void)OS_SendMessage(&bufMsgQ, tmpAddr, OS_MESSAGE_BLOCK);

    if (result < 0)
        return WM_ERRCODE_FIFO_ERROR;
    return WM_ERRCODE_OPERATING;
}

WMArm9Buf *WM_GetSystemWork(void) {
    return wm9buf;
}

WMErrCode WMi_CheckInitialized(void) {
    if (!wmInitialized)
        return WM_ERRCODE_ILLEGAL_STATE;
    return WM_ERRCODE_SUCCESS;
}

WMErrCode WMi_CheckIdle(void) {
    WMErrCode result;

    result = WMi_CheckInitialized();
    if (result != WM_ERRCODE_SUCCESS)
        return result;

    DC_InvalidateRange(&(wm9buf->status->state), sizeof(u16));
    if ((wm9buf->status->state == WM_STATE_READY) || (wm9buf->status->state == WM_STATE_STOP))
        return WM_ERRCODE_ILLEGAL_STATE;

    return WM_ERRCODE_SUCCESS;
}

WMErrCode WM_CheckStateEx(s32 paramNum, ...) {
    WMErrCode result;
    u16 now;
    u32 temp;
    char *vlist;

    result = WMi_CheckInitialized();
    if (result != WM_ERRCODE_SUCCESS)
        return result;

    DC_InvalidateRange(&(wm9buf->status->state), sizeof(u16));
    now = wm9buf->status->state;

    result = WM_ERRCODE_ILLEGAL_STATE;
    vlist = (char *)(((u32)&paramNum) & ~(WM_ARG_WORD_BYTES - 1)) + WM_ARG_WORD_BYTES;
    for (; paramNum; paramNum--) {
        temp = *(u32 *)((vlist += WM_ARG_WORD_BYTES) - WM_ARG_WORD_BYTES);
        if (temp == now)
            result = WM_ERRCODE_SUCCESS;
    }

    return result;
}

static void WmReceiveFifo(PXIFifoTag tag, u32 fifo_buf_adr, BOOL err) {
#pragma unused(tag)
    WMCallback *callback_p = (WMCallback *)fifo_buf_adr;

    if (err)
        return;

    DC_InvalidateRange(wm9buf->fifo7to9, WM_FIFO_BUF_SIZE);
    DC_InvalidateRange(wm9buf->status, WM_STATUS_BUF_SIZE);

    if (callback_p->apiid >= WM_NUM_OF_CALLBACK) {
        if (callback_p->apiid == WM_APIID_INDICATION) {
            if (callback_p->errcode == WM_ERRCODE_FLASH_ERROR)
                OS_Terminate();
            if (wm9buf->indCallback != NULL)
                wm9buf->indCallback(callback_p);
        } else if (callback_p->apiid == WM_APIID_PORT_RECV) {
            WMPortRecvCallback *cb_Port = (WMPortRecvCallback *)callback_p;

            if (wm9buf->portCallbackTable[cb_Port->port] != NULL) {
                cb_Port->arg = wm9buf->portCallbackArgument[cb_Port->port];
                DC_InvalidateRange(cb_Port->recvBuf, wm9buf->status->mp_recvBufSize);
                (wm9buf->portCallbackTable[cb_Port->port])(cb_Port);
            }
        } else if (callback_p->apiid == WM_APIID_PORT_SEND) {
            WMPortSendCallback *cb_Port = (WMPortSendCallback *)callback_p;

            callback_p->apiid = WM_APIID_SET_MP_DATA;
            if (cb_Port->callback != NULL)
                (cb_Port->callback)(cb_Port);
        }
    } else {
        if (callback_p->apiid == WM_APIID_START_MP) {
            WMStartMPCallback *cb_StartMP = (WMStartMPCallback *)callback_p;

            if (cb_StartMP->state == WM_STATECODE_MPEND_IND ||
                cb_StartMP->state == WM_STATECODE_MP_IND) {
                if (cb_StartMP->errcode == WM_ERRCODE_SUCCESS)
                    DC_InvalidateRange(cb_StartMP->recvBuf, wm9buf->status->mp_recvBufSize);
            }
        }

        if (wm9buf->callbackTable[callback_p->apiid] != NULL)
            (wm9buf->callbackTable[callback_p->apiid])(callback_p);

        if (callback_p->apiid == WM_APIID_START_PARENT ||
            callback_p->apiid == WM_APIID_START_CONNECT) {
            u16 state;
            u16 aid;
            u8 *macAddress;

            if (callback_p->apiid == WM_APIID_START_PARENT) {
                WMStartParentCallback *cb = (WMStartParentCallback *)callback_p;
                macAddress = cb->macAddress;
                state = cb->state;
                aid = cb->aid;
            } else if (callback_p->apiid == WM_APIID_START_CONNECT) {
                WMStartParentCallback *cb = (WMStartParentCallback *)callback_p;
                state = cb->state;
                aid = cb->aid;
                macAddress = cb->macAddress;
            }

            if (state == WM_STATECODE_CONNECTED || state == WM_STATECODE_DISCONNECTED) {
                static WMPortRecvCallback cb_Port;
                u16 iPort;

                cb_Port.apiid = WM_APIID_PORT_RECV;
                cb_Port.errcode = WM_ERRCODE_SUCCESS;
                cb_Port.state = state;
                cb_Port.recvBuf = NULL;
                cb_Port.data = NULL;
                cb_Port.length = 0;
                cb_Port.aid = aid;
                cb_Port.seqNo = WM_SEQNO_INIT;
                MI_CpuCopy16(macAddress, cb_Port.macAddress, WM_SIZE_MACADDR);

                for (iPort = 0; iPort < WM_NUM_OF_PORT; iPort++) {
                    cb_Port.port = iPort;
                    if (wm9buf->portCallbackTable[iPort] != NULL) {
                        cb_Port.arg = wm9buf->portCallbackArgument[iPort];
                        (wm9buf->portCallbackTable[iPort])(&cb_Port);
                    }
                }
            }
        }

        if (callback_p->apiid == WM_APIID_END && callback_p->errcode == WM_ERRCODE_SUCCESS) {
            (void)WM_Finish();
            return;
        }
    }

    DC_InvalidateRange(wm9buf->fifo7to9, WM_FIFO_BUF_SIZE);
    WmClearFifoRecvFlag();
}

static void WmClearFifoRecvFlag(void) {
    if (OS_GetSystemWork()->wm_callback_control & WM_EXCEPTION_CB_MASK)
        OS_GetSystemWork()->wm_callback_control &= ~WM_EXCEPTION_CB_MASK;
}
