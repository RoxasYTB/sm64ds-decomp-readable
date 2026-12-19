#include "base_types.h"
#include "nitro/os/os_cache_ops.h"
#include "nitro/os/os_cpu_mode.h"
#include "nitro/mi/mi_memory_ops.h"
#include "nitro/wm/wm_functions.h"
#include "nitro/wm/wm_internal_views.h"

#define WM_CDATA_SIZE     2
#define WM_MP_ENTRY_EXTRA 2
#define WM_RECV_DATA_SIZE sizeof(((WMMpRecvBuf *)0)->data)

#define WM_BUF_ALIGN          0x20

typedef int BOOL;
#define TRUE 1
#define FALSE 0
#define NULL 0

#define WM_NUM_MAX_CHILD 15

WMErrCode WM_SetIndCallback(WMCallbackFunc handler)
{
    WMErrCode outcome;
    OSIntrMode e;

    e = OS_DisableInterrupts();

    outcome = WMi_CheckInitialized();
    if (outcome != WM_ERRCODE_SUCCESS) {
        OS_RestoreInterrupts(e);
        return outcome;
    }

    WM_GetSystemWork()->indCallback = handler;
    OS_RestoreInterrupts(e);

    return WM_ERRCODE_SUCCESS;
}

WMErrCode WM_SetPortCallback(u16 port, WMCallbackFunc handler, void* arg)
{
    WMErrCode outcome;
    OSIntrMode e;

    e = OS_DisableInterrupts();

    outcome = WMi_CheckInitialized();
    if (outcome != WM_ERRCODE_SUCCESS) {
        OS_RestoreInterrupts(e);
        return outcome;
    }

    {
        WMArm9Buf* p = WM_GetSystemWork();

        p->portCallbackTable[port] = handler;
        p->portCallbackArgument[port] = arg;
    }

    OS_RestoreInterrupts(e);

    return WM_ERRCODE_SUCCESS;
}

WMErrCode WM_ReadStatus(WMStatus* status_buf)
{
    WMErrCode outcome;
    WMArm9Buf* p = WM_GetSystemWork();

    outcome = WMi_CheckInitialized();
    if (outcome != WM_ERRCODE_SUCCESS)
        return outcome;

    if (status_buf == NULL)
        return WM_ERRCODE_INVALID_PARAM;

    DC_InvalidateRange(p->status, sizeof(WMStatus));
    MI_CpuCopyFast(p->status, status_buf, sizeof(WMStatus));

    return WM_ERRCODE_SUCCESS;
}

int WM_GetMPSendBufferSize(void)
{
    WMErrCode outcome;
    int max_send_size;
    WMArm9Buf* p = WM_GetSystemWork();

    outcome = WM_CheckStateEx(2, WM_STATE_PARENT, WM_STATE_CHILD);
    if (outcome != WM_ERRCODE_SUCCESS)
        return 0;

    DC_InvalidateRange(&(p->status->mp_flag), sizeof(u32));
    if (p->status->mp_flag == TRUE)
        return 0;

    DC_InvalidateRange(&(p->status->mp_maxSendSize), sizeof(u32));
    max_send_size = p->status->mp_maxSendSize;

    return ((max_send_size + WM_BUF_ALIGN - 1) & ~(WM_BUF_ALIGN - 1));
}

int WM_GetMPReceiveBufferSize(void)
{
    WMErrCode outcome;
    BOOL is_parent;
    int max_receive_size;
    int maxEntry;
    WMArm9Buf* p = WM_GetSystemWork();

    outcome = WM_CheckStateEx(2, WM_STATE_PARENT, WM_STATE_CHILD);
    if (outcome != WM_ERRCODE_SUCCESS)
        return 0;

    DC_InvalidateRange(&(p->status->mp_flag), sizeof(u32));
    if (p->status->mp_flag == TRUE)
        return 0;

    DC_InvalidateRange(&(p->status->aid), sizeof(u16));
    is_parent = (p->status->aid == 0) ? TRUE : FALSE;
    DC_InvalidateRange(&(p->status->mp_maxRecvSize), sizeof(u16));
    max_receive_size = p->status->mp_maxRecvSize;

    if (is_parent == TRUE) {
        DC_InvalidateRange(&(p->status->pparam.maxEntry), sizeof(u16));
        maxEntry = p->status->pparam.maxEntry;
        return (int)((sizeof(WMMpRecvHeader) - sizeof(WMMpRecvData)
                      + ((sizeof(WMMpRecvData) + max_receive_size - WM_CDATA_SIZE + WM_MP_ENTRY_EXTRA)
                         * maxEntry)
                      + WM_BUF_ALIGN - 1)
                     & ~(WM_BUF_ALIGN - 1))
                * 2;
    } else {
        return (int)((sizeof(WMMpRecvBuf) + max_receive_size - WM_RECV_DATA_SIZE + WM_BUF_ALIGN - 1)
                     & ~(WM_BUF_ALIGN - 1))
                * 2;
    }
}

WMMpRecvData* WM_ReadMPData(const WMMpRecvHeader* header, u16 aid)
{
    int i;
    WMErrCode outcome;
    WMMpRecvData* recvdata_p[WM_NUM_MAX_CHILD];
    WMArm9Buf* p = WM_GetSystemWork();

    outcome = WMi_CheckInitialized();
    if (outcome != WM_ERRCODE_SUCCESS)
        return NULL;

    if ((aid < 1) || (aid > WM_NUM_MAX_CHILD))
        return NULL;

    DC_InvalidateRange(&(p->status->child_bitmap), sizeof(u16));
    if (0 == (p->status->child_bitmap & (0x0001 << aid)))
        return NULL;

    if (header->count == 0)
        return NULL;

    recvdata_p[0] = (WMMpRecvData*)(header->data);

    i = 0;
    do {
        if (recvdata_p[i]->aid == aid)
            return recvdata_p[i];

        ++i;
        recvdata_p[i] = (WMMpRecvData*)((u32)(recvdata_p[i - 1]) + header->length);
    } while (i < header->count);

    return NULL;
}

u16 WM_GetAllowedChannel(void)
{
    WMErrCode outcome;
    WMArm9Buf* p = WM_GetSystemWork();

    outcome = WMi_CheckIdle();
    if (outcome != WM_ERRCODE_SUCCESS)
        return 0;

    DC_InvalidateRange(&(p->status->allowedChannel), sizeof(u16));
    return p->status->allowedChannel;
}

WMLinkLevel WM_GetLinkLevel(void)
{
    WMErrCode outcome;
    WMArm9Buf* p = WM_GetSystemWork();

    outcome = WMi_CheckInitialized();
    if (outcome != WM_ERRCODE_SUCCESS)
        return WM_LINK_LEVEL_0;

    DC_InvalidateRange(&(p->status->state), sizeof(u16));
    switch (p->status->state) {
        case WM_STATE_MP_PARENT:
            DC_InvalidateRange(&(p->status->child_bitmap), sizeof(u16));
            if (p->status->child_bitmap == 0)
                return WM_LINK_LEVEL_0;
        case WM_STATE_MP_CHILD:
        case WM_STATE_DCF_CHILD:
            DC_InvalidateRange(&(p->status->linkLevel), sizeof(u16));
            return (WMLinkLevel)(p->status->linkLevel);
    }

    return WM_LINK_LEVEL_0;
}
