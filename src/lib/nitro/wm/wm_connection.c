#include "base_types.h"
#include "nitro/os/os_cache_ops.h"
#include "nitro/mi/mi_memory_ops.h"
#include "nitro/wm/wm_functions.h"
#include "nitro/wm/wm_internal_views.h"

#define WM_BEACON_PERIOD_MIN    10
#define WM_BEACON_PERIOD_MAX    1000
#define WM_CHANNEL_MIN          1
#define WM_CHANNEL_MAX          14
#define WM_PARENT_BUF_FIXED     0x14a
#define WM_PARENT_BUF_OVERHEAD  0x26
#define WM_CHILD_BUF_FIXED      0x70
#define WM_CHILD_BUF_OVERHEAD   0x20
#define WM_BUF_LIMIT            5600

typedef int BOOL;
#define TRUE 1
#define FALSE 0
#define NULL 0

#define WM_SIZE_USER_GAMEINFO 0x70
#define WM_SIZE_MP_DATA_MAX 0x200
#define WM_SIZE_KS_PARENT_DATA 0x24
#define WM_SIZE_KS_CHILD_DATA 0x2
#define WM_SIZE_MP_PARENT_PADDING 0x6
#define WM_SIZE_MP_CHILD_PADDING 0x4
#define WM_SIZE_CHILD_SSID 0x18
#define WM_NUM_MAX_CHILD 15

typedef struct WMStartScanReq {
    u16 apiid;
    u16 channel;
    WMBssDesc* scan_buf;
    u16 max_channel_time;
    u16 bssid[3];
} WMStartScanReq;

typedef struct WMStartConnectReq {
    u16 apiid;
    u16 reserved;
    WMBssDesc* info_ptr;
    u8 ssid[WM_SIZE_CHILD_SSID];
} WMStartConnectReq;

static BOOL wm_check_parent_param(const WMParentParam* parameter);

WMErrCode WM_Enable(WMCallbackFunc handler)
{
    WMErrCode outcome;

    outcome = WM_CheckStateEx(1, WM_STATE_READY);
    if (outcome != WM_ERRCODE_SUCCESS)
        return outcome;
    WM_SetCallbackTable(WM_APIID_ENABLE, handler);
    {
        WMArm9Buf* cursor = WM_GetSystemWork();

        outcome = WM_SendCommand(WM_APIID_ENABLE, 3, (u32)(cursor->WM7), (u32)(cursor->status), (u32)(cursor->fifo7to9));
        if (outcome != WM_ERRCODE_SUCCESS)
            return outcome;
    }
    return WM_ERRCODE_OPERATING;
}

WMErrCode WM_Disable(WMCallbackFunc handler)
{
    WMErrCode outcome;

    outcome = WM_CheckStateEx(1, WM_STATE_STOP);
    if (outcome != WM_ERRCODE_SUCCESS)
        return outcome;
    WM_SetCallbackTable(WM_APIID_DISABLE, handler);
    outcome = WM_SendCommand(WM_APIID_DISABLE, 0);
    if (outcome != WM_ERRCODE_SUCCESS)
        return outcome;
    return WM_ERRCODE_OPERATING;
}

WMErrCode WM_PowerOn(WMCallbackFunc handler)
{
    WMErrCode outcome;

    outcome = WM_CheckStateEx(1, WM_STATE_STOP);
    if (outcome != WM_ERRCODE_SUCCESS)
        return outcome;
    WM_SetCallbackTable(WM_APIID_POWER_ON, handler);
    outcome = WM_SendCommand(WM_APIID_POWER_ON, 0);
    if (outcome != WM_ERRCODE_SUCCESS)
        return outcome;
    return WM_ERRCODE_OPERATING;
}

WMErrCode WM_PowerOff(WMCallbackFunc handler)
{
    WMErrCode outcome;

    outcome = WM_CheckStateEx(1, WM_STATE_IDLE);
    if (outcome != WM_ERRCODE_SUCCESS)
        return outcome;
    WM_SetCallbackTable(WM_APIID_POWER_OFF, handler);
    outcome = WM_SendCommand(WM_APIID_POWER_OFF, 0);
    if (outcome != WM_ERRCODE_SUCCESS)
        return outcome;
    return WM_ERRCODE_OPERATING;
}

WMErrCode WM_Initialize(void* wmSysBuf, WMCallbackFunc handler, u16 dmaNo)
{
    WMErrCode outcome;

    outcome = WM_Init(wmSysBuf, dmaNo);
    if (outcome != WM_ERRCODE_SUCCESS)
        return outcome;
    WM_SetCallbackTable(WM_APIID_INITIALIZE, handler);
    {
        WMArm9Buf* cursor = WM_GetSystemWork();

        outcome = WM_SendCommand(WM_APIID_INITIALIZE, 3, (u32)(cursor->WM7), (u32)(cursor->status), (u32)(cursor->fifo7to9));
        if (outcome != WM_ERRCODE_SUCCESS)
            return outcome;
    }
    return WM_ERRCODE_OPERATING;
}

WMErrCode WM_Reset(WMCallbackFunc handler)
{
    WMErrCode outcome;

    outcome = WMi_CheckIdle();
    if (outcome != WM_ERRCODE_SUCCESS)
        return outcome;
    WM_SetCallbackTable(WM_APIID_RESET, handler);
    outcome = WM_SendCommand(WM_APIID_RESET, 0);
    if (outcome != WM_ERRCODE_SUCCESS)
        return outcome;
    return WM_ERRCODE_OPERATING;
}

WMErrCode WM_End(WMCallbackFunc handler)
{
    WMErrCode outcome;

    outcome = WM_CheckStateEx(1, WM_STATE_IDLE);
    if (outcome != WM_ERRCODE_SUCCESS)
        return outcome;
    WM_SetCallbackTable(WM_APIID_END, handler);
    outcome = WM_SendCommand(WM_APIID_END, 0);
    if (outcome != WM_ERRCODE_SUCCESS)
        return outcome;
    return WM_ERRCODE_OPERATING;
}

WMErrCode WM_SetParentParameter(WMCallbackFunc handler, const WMParentParam* ppara_buf)
{
    WMErrCode outcome;

    outcome = WM_CheckStateEx(1, WM_STATE_IDLE);
    if (outcome != WM_ERRCODE_SUCCESS)
        return outcome;
    if (ppara_buf == NULL)
        return WM_ERRCODE_INVALID_PARAM;
    if (ppara_buf->userGameInfoLength > 0) {
        if (ppara_buf->userGameInfo == NULL)
            return WM_ERRCODE_INVALID_PARAM;
    }
    if ((ppara_buf->parentMaxSize
                 + (ppara_buf->KS_Flag ? WM_SIZE_KS_PARENT_DATA + WM_SIZE_MP_PARENT_PADDING : 0)
         > WM_SIZE_MP_DATA_MAX)
        || (ppara_buf->childMaxSize
                    + (ppara_buf->KS_Flag ? WM_SIZE_KS_CHILD_DATA + WM_SIZE_MP_CHILD_PADDING : 0)
            > WM_SIZE_MP_DATA_MAX))
        return WM_ERRCODE_INVALID_PARAM;
    wm_check_parent_param(ppara_buf);
    WM_SetCallbackTable(WM_APIID_SET_P_PARAM, handler);
    DC_StoreRange((void*)ppara_buf, sizeof(WMParentParam));
    if (ppara_buf->userGameInfoLength > 0)
        DC_StoreRange(ppara_buf->userGameInfo, ppara_buf->userGameInfoLength);
    outcome = WM_SendCommand(WM_APIID_SET_P_PARAM, 1, (u32)ppara_buf);
    if (outcome != WM_ERRCODE_SUCCESS)
        return outcome;
    return WM_ERRCODE_OPERATING;
}

static BOOL wm_check_parent_param(const WMParentParam* parameter)
{
    if (parameter->userGameInfoLength > WM_SIZE_USER_GAMEINFO)
        return FALSE;
    if ((parameter->beacon_period < WM_BEACON_PERIOD_MIN) || (parameter->beacon_period > WM_BEACON_PERIOD_MAX))
        return FALSE;
    if ((parameter->channel < WM_CHANNEL_MIN) || (parameter->channel > WM_CHANNEL_MAX))
        return FALSE;
    if ((WM_PARENT_BUF_FIXED + (parameter->parentMaxSize + WM_PARENT_BUF_OVERHEAD) * 4)
                + parameter->maxEntry * (WM_CHILD_BUF_FIXED + (parameter->childMaxSize + WM_CHILD_BUF_OVERHEAD) * 4)
        > WM_BUF_LIMIT)
        return FALSE;
    return TRUE;
}

WMErrCode WM_StartParent(WMCallbackFunc handler)
{
    WMErrCode outcome;

    outcome = WM_CheckStateEx(1, WM_STATE_IDLE);
    if (outcome != WM_ERRCODE_SUCCESS)
        return outcome;
    WM_SetCallbackTable(WM_APIID_START_PARENT, handler);
    outcome = WM_SendCommand(WM_APIID_START_PARENT, 0);
    if (outcome != WM_ERRCODE_SUCCESS)
        return outcome;
    return WM_ERRCODE_OPERATING;
}

WMErrCode WM_StartScan(WMCallbackFunc handler, const WMScanParam* parameter)
{
    WMErrCode outcome;

    outcome = WM_CheckStateEx(3, WM_STATE_IDLE, WM_STATE_CLASS1, WM_STATE_SCAN);
    if (outcome != WM_ERRCODE_SUCCESS)
        return outcome;
    if (parameter == NULL)
        return WM_ERRCODE_INVALID_PARAM;
    if (parameter->scan_buf == NULL)
        return WM_ERRCODE_INVALID_PARAM;
    if ((parameter->channel < WM_CHANNEL_MIN) || (parameter->channel > WM_CHANNEL_MAX))
        return WM_ERRCODE_INVALID_PARAM;
    DC_StoreRange((void*)parameter, sizeof(WMScanParam));
    WM_SetCallbackTable(WM_APIID_START_SCAN, handler);
    {
        WMStartScanReq* req = (WMStartScanReq*)WM_GetSystemWork()->fifo9to7;

        req->apiid = WM_APIID_START_SCAN;
        req->channel = parameter->channel;
        req->scan_buf = parameter->scan_buf;
        req->max_channel_time = parameter->max_channel_time;
        req->bssid[0] = parameter->bssid[0];
        req->bssid[1] = parameter->bssid[1];
        req->bssid[2] = parameter->bssid[2];
        outcome = WM_SendCommand(WM_APIID_START_SCAN, 0);
        if (outcome != WM_ERRCODE_SUCCESS)
            return outcome;
    }
    return WM_ERRCODE_OPERATING;
}

WMErrCode WM_StartConnect(WMCallbackFunc handler, const WMBssDesc* info_ptr, const u8* ssid)
{
    WMErrCode outcome;

    outcome = WM_CheckStateEx(1, WM_STATE_IDLE);
    if (outcome != WM_ERRCODE_SUCCESS)
        return outcome;
    if (info_ptr == NULL)
        return WM_ERRCODE_INVALID_PARAM;
    DC_StoreRange((void*)info_ptr, sizeof(WMBssDesc));
    WM_SetCallbackTable(WM_APIID_START_CONNECT, handler);
    {
        WMStartConnectReq* req = (WMStartConnectReq*)WM_GetSystemWork()->fifo9to7;

        req->apiid = WM_APIID_START_CONNECT;
        req->info_ptr = (WMBssDesc*)info_ptr;
        if (ssid != NULL) {
            MI_CpuCopy8(ssid, req->ssid, WM_SIZE_CHILD_SSID);
        } else {
            MI_CpuClear8(req->ssid, WM_SIZE_CHILD_SSID);
        }
        outcome = WM_SendCommand(WM_APIID_START_CONNECT, 0);
        if (outcome != WM_ERRCODE_SUCCESS)
            return outcome;
    }
    return WM_ERRCODE_OPERATING;
}

WMErrCode WM_Disconnect(WMCallbackFunc handler, u16 aid)
{
    WMErrCode outcome;
    WMArm9Buf* cursor = WM_GetSystemWork();

    outcome = WM_CheckStateEx(
            5, WM_STATE_PARENT, WM_STATE_MP_PARENT, WM_STATE_CHILD, WM_STATE_MP_CHILD, WM_STATE_DCF_CHILD
    );
    if (outcome != WM_ERRCODE_SUCCESS)
        return outcome;
    if ((cursor->status->state == WM_STATE_PARENT) || (cursor->status->state == WM_STATE_MP_PARENT)) {
        if ((aid < 1) || (aid > WM_NUM_MAX_CHILD))
            return WM_ERRCODE_INVALID_PARAM;
        DC_InvalidateRange(&(cursor->status->child_bitmap), sizeof(u16));
        if (!(cursor->status->child_bitmap & (0x0001 << aid)))
            return WM_ERRCODE_NO_CHILD;
    } else {
        if (aid != 0)
            return WM_ERRCODE_INVALID_PARAM;
    }
    WM_SetCallbackTable(WM_APIID_DISCONNECT, handler);
    outcome = WM_SendCommand(WM_APIID_DISCONNECT, 1, (u32)(0x0001 << aid));
    if (outcome != WM_ERRCODE_SUCCESS)
        return outcome;
    return WM_ERRCODE_OPERATING;
}
