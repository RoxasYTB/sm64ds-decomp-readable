#include "base_types.h"
#include "nitro/os/os_cache_ops.h"
#include "nitro/wm/wm_functions.h"
#include "nitro/wm/wm_internal_views.h"

#define WM_APIID_SET_MP_PARENT_FLAG 0x23
#define WM_MP_PARENT_OVERHEAD 4
#define WM_MP_CHILD_OVERHEAD  2

#define WM_BUF_ALIGN          0x20
#define WM_RECV_BUF_ALIGN     0x40

typedef int BOOL;
#define TRUE 1
#define FALSE 0
#define NULL 0

WMErrCode WM_StartMPEx(
        WMCallbackFunc callback,
        u16* recvBuf,
        u16 recvBufSize,
        u16* sendBuf,
        u16 sendBufSize,
        u16 mpFreq,
        u16 defaultRetryCount,
        BOOL minPollBmpMode,
        BOOL singlePacketMode,
        BOOL fixFreqMode,
        BOOL ignoreFatalError
)
{
    WMArm9Buf* p;
    WMErrCode result;

    p = WM_GetSystemWork();
    result = WM_CheckStateEx(2, WM_STATE_PARENT, WM_STATE_CHILD);
    if (result != WM_ERRCODE_SUCCESS)
        return result;
    DC_InvalidateRange(&p->status->mp_flag, sizeof(u32));
    if (p->status->mp_flag == TRUE)
        return WM_ERRCODE_ILLEGAL_STATE;
    if (recvBufSize < WM_GetMPReceiveBufferSize())
        return WM_ERRCODE_INVALID_PARAM;
    if (recvBufSize & (WM_RECV_BUF_ALIGN - 1))
        return WM_ERRCODE_INVALID_PARAM;
    if (sendBufSize < WM_GetMPSendBufferSize())
        return WM_ERRCODE_INVALID_PARAM;
    if (sendBufSize & (WM_BUF_ALIGN - 1))
        return WM_ERRCODE_INVALID_PARAM;
    WM_SetCallbackTable(WM_APIID_START_MP, callback);
    result = WM_SendCommand(
            WM_APIID_START_MP,
            10,
            (u32)recvBuf,
            (u32)recvBufSize / 2,
            (u32)sendBuf,
            (u32)sendBufSize,
            (u32)mpFreq,
            (u32)defaultRetryCount,
            (u32)minPollBmpMode,
            (u32)singlePacketMode,
            (u32)fixFreqMode,
            (u32)ignoreFatalError
    );
    if (result == WM_ERRCODE_SUCCESS)
        result = WM_ERRCODE_OPERATING;
    return result;
}

WMErrCode WMi_SetMPParentFlag(WMCallbackFunc callback, u32 param)
{
    WMErrCode result;

    (void)WM_GetSystemWork();
    result = WM_CheckStateEx(1, WM_STATE_MP_PARENT);
    if (result != WM_ERRCODE_SUCCESS)
        return result;
    WM_SetCallbackTable(WM_APIID_SET_MP_PARENT_FLAG, callback);
    result = WM_SendCommand(WM_APIID_SET_MP_PARENT_FLAG, 1, param);
    if (result == WM_ERRCODE_SUCCESS)
        result = WM_ERRCODE_OPERATING;
    return result;
}

WMErrCode WM_SetMPDataToPortEx(
        WMCallbackFunc callback,
        void* arg,
        const u16* sendData,
        u16 sendDataSize,
        u16 destBitmap,
        u16 port,
        u16 prio
)
{
    int maxSendSize;
    u16 childBitmap;
    WMArm9Buf* p;
    WMErrCode result;
    BOOL isParent;

    childBitmap = 0x0001;
    p = WM_GetSystemWork();
    result = WM_CheckStateEx(2, WM_STATE_MP_PARENT, WM_STATE_MP_CHILD);
    if (result != WM_ERRCODE_SUCCESS)
        return result;

    DC_InvalidateRange(&p->status->mp_maxSendSize, sizeof(u16));
    maxSendSize = p->status->mp_maxSendSize;
    DC_InvalidateRange(&p->status->aid, sizeof(u16));
    isParent = (p->status->aid == 0) ? TRUE : FALSE;
    if (isParent == TRUE) {
        DC_InvalidateRange(&p->status->child_bitmap, sizeof(u16));
        childBitmap = p->status->child_bitmap;
        DC_InvalidateRange(&p->status->mp_readyBitmap, sizeof(u16));
    }

    if (sendData == NULL)
        return WM_ERRCODE_INVALID_PARAM;
    if (childBitmap == 0)
        return WM_ERRCODE_NO_CHILD;
    if (sendDataSize + (isParent ? WM_MP_PARENT_OVERHEAD : WM_MP_CHILD_OVERHEAD) > maxSendSize)
        return WM_ERRCODE_INVALID_PARAM;
    if (sendDataSize == 0)
        return WM_ERRCODE_INVALID_PARAM;

    DC_StoreRange((void*)sendData, sendDataSize);
    result = WM_SendCommand(
            WM_APIID_SET_MP_DATA,
            7,
            (u32)sendData,
            (u32)sendDataSize,
            (u32)destBitmap,
            (u32)port,
            (u32)prio,
            (u32)callback,
            (u32)arg
    );
    if (result != WM_ERRCODE_SUCCESS)
        return result;
    return WM_ERRCODE_OPERATING;
}

WMErrCode WM_SetMPDataToPort(
        WMCallbackFunc callback, const u16* sendData, u16 sendDataSize, u16 destBitmap, u16 port, u16 prio
)
{
    return WM_SetMPDataToPortEx(callback, NULL, sendData, sendDataSize, destBitmap, port, prio);
}
