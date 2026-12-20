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

static u16 s_wm_initialized;
static WMArm9Buf* s_wm9_buffer;
static OSMessageQueue s_msg_queue;
static OSMessage s_msg_buffer[WM_BUF_MSG_NUM];
static u32 s_fifo_buffer[WM_BUF_MSG_NUM][WM_FIFO_BUF_SIZE / sizeof(u32)] __attribute__((aligned(32)));

static void wm_receive_fifo(PXIFifoTag tag, u32 fifo_buf_adr, BOOL err);
static void wm_clear_fifo_recv_flag(void);

WMErrCode WM_Init(void* wmSysBuf, u16 dmaNo)
{
    if (s_wm_initialized)
        return WM_ERRCODE_ILLEGAL_STATE;
    s_wm_initialized = 1;

    if (wmSysBuf == NULL) {
        s_wm_initialized = 0;
        return WM_ERRCODE_INVALID_PARAM;
    }
    if (dmaNo > MI_DMA_MAX_NUM) {
        s_wm_initialized = 0;
        return WM_ERRCODE_INVALID_PARAM;
    }
    if ((u32)wmSysBuf & WM_BUF_ALIGN_MASK) {
        s_wm_initialized = 0;
        return WM_ERRCODE_INVALID_PARAM;
    }

    PXI_Init();
    if (!PXI_IsCallbackReady(PXI_FIFO_TAG_WM, PXI_PROC_ARM7)) {
        s_wm_initialized = 0;
        return WM_ERRCODE_WM_DISABLE;
    }

    DC_InvalidateRange(wmSysBuf, WM_SYSTEM_BUF_SIZE);
    MI_DmaClear32(dmaNo, wmSysBuf, WM_SYSTEM_BUF_SIZE);

    s_wm9_buffer = wmSysBuf;
    s_wm9_buffer->WM7 = (void*)((u32)s_wm9_buffer + WM_ARM9WM_BUF_SIZE);
    s_wm9_buffer->status = (WMStatus*)((u32)(s_wm9_buffer->WM7) + WM_ARM7WM_BUF_SIZE);
    s_wm9_buffer->fifo9to7 = (void*)((u32)(s_wm9_buffer->status) + WM_STATUS_BUF_SIZE);
    s_wm9_buffer->fifo7to9 = (void*)((u32)(s_wm9_buffer->fifo9to7) + WM_FIFO_BUF_SIZE);

    wm_clear_fifo_recv_flag();
    s_wm9_buffer->dmaNo = dmaNo;
    s_wm9_buffer->initCleared = 0;

    {
        s32 i;
        for (i = 0; i < WM_NUM_OF_PORT; i++)
            (void)WM_SetPortCallback(i, NULL, NULL);
    }

    OS_InitMessageQueue(&s_msg_queue, s_msg_buffer, WM_BUF_MSG_NUM);
    {
        s32 i;
        for (i = 0; i < WM_BUF_MSG_NUM; i++)
            (void)OS_SendMessage(&s_msg_queue, s_fifo_buffer[i], OS_MESSAGE_BLOCK);
    }

    PXI_SetFifoRecvCallback(PXI_FIFO_TAG_WM, wm_receive_fifo);
    return WM_ERRCODE_SUCCESS;
}

WMErrCode WM_Finish(void)
{
    WMErrCode outcome;

    outcome = WMi_CheckInitialized();
    if (outcome != WM_ERRCODE_SUCCESS)
        return WM_ERRCODE_ILLEGAL_STATE;

    outcome = WM_CheckStateEx(1, WM_STATE_READY);
    if (outcome != WM_ERRCODE_SUCCESS)
        return outcome;

    wm_clear_fifo_recv_flag();
    PXI_SetFifoRecvCallback(PXI_FIFO_TAG_WM, NULL);
    s_wm9_buffer = 0;
    s_wm_initialized = 0;

    return WM_ERRCODE_SUCCESS;
}

void WM_SetCallbackTable(WMApiid id, WMCallbackFunc callback)
{
    s_wm9_buffer->callbackTable[id] = callback;
}

WMErrCode WM_SendCommand(WMApiid id, u16 paramNum, ...)
{
    u32* fifo_buf;
    char* vlist;
    s32 i;
    int outcome;

    (void)OS_ReceiveMessage(&s_msg_queue, (OSMessage*)&fifo_buf, OS_MESSAGE_BLOCK);

    if (paramNum == 0) {
        DC_StoreRange(s_wm9_buffer->fifo9to7, WM_FIFO_BUF_SIZE);
        DC_InvalidateRange(fifo_buf, WM_FIFO_BUF_SIZE);
        MI_DmaCopy32(s_wm9_buffer->dmaNo, s_wm9_buffer->fifo9to7, fifo_buf, WM_FIFO_BUF_SIZE);
    }

    *(u16*)fifo_buf = (u16)id;
    vlist = (char*)(((u32)&paramNum) & ~(WM_ARG_WORD_BYTES - 1)) + WM_ARG_WORD_BYTES;
    for (i = 0; i < paramNum; i++)
        *(fifo_buf + i + 1) = *(u32*)((vlist += WM_ARG_WORD_BYTES) - WM_ARG_WORD_BYTES);

    DC_StoreRange(fifo_buf, WM_FIFO_BUF_SIZE);
    outcome = PXI_SendWordByFifo(PXI_FIFO_TAG_WM, (u32)fifo_buf, FALSE);
    (void)OS_SendMessage(&s_msg_queue, fifo_buf, OS_MESSAGE_BLOCK);

    if (outcome < 0)
        return WM_ERRCODE_FIFO_ERROR;
    return WM_ERRCODE_OPERATING;
}

WMArm9Buf* WM_GetSystemWork(void)
{
    return s_wm9_buffer;
}

WMErrCode WMi_CheckInitialized(void)
{
    if (!s_wm_initialized)
        return WM_ERRCODE_ILLEGAL_STATE;
    return WM_ERRCODE_SUCCESS;
}

WMErrCode WMi_CheckIdle(void)
{
    WMErrCode outcome;

    outcome = WMi_CheckInitialized();
    if (outcome != WM_ERRCODE_SUCCESS)
        return outcome;

    DC_InvalidateRange(&(s_wm9_buffer->status->state), sizeof(u16));
    if ((s_wm9_buffer->status->state == WM_STATE_READY) || (s_wm9_buffer->status->state == WM_STATE_STOP))
        return WM_ERRCODE_ILLEGAL_STATE;

    return WM_ERRCODE_SUCCESS;
}

WMErrCode WM_CheckStateEx(s32 paramNum, ...)
{
    WMErrCode outcome;
    u16 now;
    u32 arg_word;
    char* vlist;

    outcome = WMi_CheckInitialized();
    if (outcome != WM_ERRCODE_SUCCESS)
        return outcome;

    DC_InvalidateRange(&(s_wm9_buffer->status->state), sizeof(u16));
    now = s_wm9_buffer->status->state;

    outcome = WM_ERRCODE_ILLEGAL_STATE;
    vlist = (char*)(((u32)&paramNum) & ~(WM_ARG_WORD_BYTES - 1)) + WM_ARG_WORD_BYTES;
    for (; paramNum; paramNum--) {
        arg_word = *(u32*)((vlist += WM_ARG_WORD_BYTES) - WM_ARG_WORD_BYTES);
        if (arg_word == now)
            outcome = WM_ERRCODE_SUCCESS;
    }

    return outcome;
}

static void wm_receive_fifo(PXIFifoTag tag, u32 fifo_buf_adr, BOOL err)
{
#pragma unused(tag)
    WMCallback* callback_p = (WMCallback*)fifo_buf_adr;

    if (err)
        return;

    DC_InvalidateRange(s_wm9_buffer->fifo7to9, WM_FIFO_BUF_SIZE);
    DC_InvalidateRange(s_wm9_buffer->status, WM_STATUS_BUF_SIZE);

    if (callback_p->apiid >= WM_NUM_OF_CALLBACK) {
        if (callback_p->apiid == WM_APIID_INDICATION) {
            if (callback_p->errcode == WM_ERRCODE_FLASH_ERROR)
                OS_Terminate();
            if (s_wm9_buffer->indCallback != NULL)
                s_wm9_buffer->indCallback(callback_p);
        } else if (callback_p->apiid == WM_APIID_PORT_RECV) {
            WMPortRecvCallback* cb_Port = (WMPortRecvCallback*)callback_p;

            if (s_wm9_buffer->portCallbackTable[cb_Port->port] != NULL) {
                cb_Port->arg = s_wm9_buffer->portCallbackArgument[cb_Port->port];
                DC_InvalidateRange(cb_Port->recv_buf, s_wm9_buffer->status->mp_recvBufSize);
                (s_wm9_buffer->portCallbackTable[cb_Port->port])(cb_Port);
            }
        } else if (callback_p->apiid == WM_APIID_PORT_SEND) {
            WMPortSendCallback* cb_Port = (WMPortSendCallback*)callback_p;

            callback_p->apiid = WM_APIID_SET_MP_DATA;
            if (cb_Port->callback != NULL)
                (cb_Port->callback)(cb_Port);
        }
    } else {
        if (callback_p->apiid == WM_APIID_START_MP) {
            WMStartMPCallback* cb_start_mp = (WMStartMPCallback*)callback_p;

            if (cb_start_mp->state == WM_STATECODE_MPEND_IND || cb_start_mp->state == WM_STATECODE_MP_IND) {
                if (cb_start_mp->errcode == WM_ERRCODE_SUCCESS)
                    DC_InvalidateRange(cb_start_mp->recv_buf, s_wm9_buffer->status->mp_recvBufSize);
            }
        }

        if (s_wm9_buffer->callbackTable[callback_p->apiid] != NULL)
            (s_wm9_buffer->callbackTable[callback_p->apiid])(callback_p);

        if (callback_p->apiid == WM_APIID_START_PARENT || callback_p->apiid == WM_APIID_START_CONNECT) {
            u16 state;
            u16 aid;
            u8* macAddress;

            if (callback_p->apiid == WM_APIID_START_PARENT) {
                WMStartParentCallback* cb = (WMStartParentCallback*)callback_p;
                macAddress = cb->macAddress;
                state = cb->state;
                aid = cb->aid;
            } else if (callback_p->apiid == WM_APIID_START_CONNECT) {
                WMStartParentCallback* cb = (WMStartParentCallback*)callback_p;
                state = cb->state;
                aid = cb->aid;
                macAddress = cb->macAddress;
            }

            if (state == WM_STATECODE_CONNECTED || state == WM_STATECODE_DISCONNECTED) {
                static WMPortRecvCallback cb_Port;
                u16 i_port;

                cb_Port.apiid = WM_APIID_PORT_RECV;
                cb_Port.errcode = WM_ERRCODE_SUCCESS;
                cb_Port.state = state;
                cb_Port.recv_buf = NULL;
                cb_Port.data = NULL;
                cb_Port.length = 0;
                cb_Port.aid = aid;
                cb_Port.seqNo = WM_SEQNO_INIT;
                MI_CpuCopy16(macAddress, cb_Port.macAddress, WM_SIZE_MACADDR);

                for (i_port = 0; i_port < WM_NUM_OF_PORT; i_port++) {
                    cb_Port.port = i_port;
                    if (s_wm9_buffer->portCallbackTable[i_port] != NULL) {
                        cb_Port.arg = s_wm9_buffer->portCallbackArgument[i_port];
                        (s_wm9_buffer->portCallbackTable[i_port])(&cb_Port);
                    }
                }
            }
        }

        if (callback_p->apiid == WM_APIID_END && callback_p->errcode == WM_ERRCODE_SUCCESS) {
            (void)WM_Finish();
            return;
        }
    }

    DC_InvalidateRange(s_wm9_buffer->fifo7to9, WM_FIFO_BUF_SIZE);
    wm_clear_fifo_recv_flag();
}

static void wm_clear_fifo_recv_flag(void)
{
    if (OS_GetSystemWork()->wm_callback_control & WM_EXCEPTION_CB_MASK)
        OS_GetSystemWork()->wm_callback_control &= ~WM_EXCEPTION_CB_MASK;
}
