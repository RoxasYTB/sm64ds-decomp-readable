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
        u16* recv_buf,
        u16 recvBufSize,
        u16* sendBuf,
        u16 sendBufSize,
        u16 mp_freq,
        u16 default_retry_count,
        BOOL min_poll_bmp_mode,
        BOOL singlePacketMode,
        BOOL fix_freq_mode,
        BOOL ignore_fatal_error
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
            (u32)recv_buf,
            (u32)recvBufSize / 2,
            (u32)sendBuf,
            (u32)sendBufSize,
            (u32)mp_freq,
            (u32)default_retry_count,
            (u32)min_poll_bmp_mode,
            (u32)singlePacketMode,
            (u32)fix_freq_mode,
            (u32)ignore_fatal_error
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
        const u16* send_data,
        u16 send_data_size,
        u16 dest_bitmap,
        u16 port,
        u16 prio
)
{
    int max_send_size;
    u16 childBitmap;
    WMArm9Buf* p;
    WMErrCode result;
    BOOL is_parent;

    childBitmap = 0x0001;
    p = WM_GetSystemWork();
    result = WM_CheckStateEx(2, WM_STATE_MP_PARENT, WM_STATE_MP_CHILD);
    if (result != WM_ERRCODE_SUCCESS)
        return result;

    DC_InvalidateRange(&p->status->mp_maxSendSize, sizeof(u16));
    max_send_size = p->status->mp_maxSendSize;
    DC_InvalidateRange(&p->status->aid, sizeof(u16));
    is_parent = (p->status->aid == 0) ? TRUE : FALSE;
    if (is_parent == TRUE) {
        DC_InvalidateRange(&p->status->child_bitmap, sizeof(u16));
        childBitmap = p->status->child_bitmap;
        DC_InvalidateRange(&p->status->mp_readyBitmap, sizeof(u16));
    }

    if (send_data == NULL)
        return WM_ERRCODE_INVALID_PARAM;
    if (childBitmap == 0)
        return WM_ERRCODE_NO_CHILD;
    if (send_data_size + (is_parent ? WM_MP_PARENT_OVERHEAD : WM_MP_CHILD_OVERHEAD) > max_send_size)
        return WM_ERRCODE_INVALID_PARAM;
    if (send_data_size == 0)
        return WM_ERRCODE_INVALID_PARAM;

    DC_StoreRange((void*)send_data, send_data_size);
    result = WM_SendCommand(
            WM_APIID_SET_MP_DATA,
            7,
            (u32)send_data,
            (u32)send_data_size,
            (u32)dest_bitmap,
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
        WMCallbackFunc callback, const u16* send_data, u16 send_data_size, u16 dest_bitmap, u16 port, u16 prio
)
{
    return WM_SetMPDataToPortEx(callback, NULL, send_data, send_data_size, dest_bitmap, port, prio);
}
