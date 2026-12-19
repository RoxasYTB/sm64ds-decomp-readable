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
    WMBssDesc *scanBuf;
    u16 maxChannelTime;
    u16 bssid[3];
} WMStartScanReq;

typedef struct WMStartConnectReq {
    u16 apiid;
    u16 reserved;
    WMBssDesc *pInfo;
    u8 ssid[WM_SIZE_CHILD_SSID];
} WMStartConnectReq;

static BOOL WmCheckParentParameter(const WMParentParam *param);

WMErrCode WM_Enable(WMCallbackFunc callback) {
    WMErrCode result;

    result = WM_CheckStateEx(1, WM_STATE_READY);
    if (result != WM_ERRCODE_SUCCESS)
        return result;
    WM_SetCallbackTable(WM_APIID_ENABLE, callback);
    {
        WMArm9Buf *p = WM_GetSystemWork();

        result =
            WM_SendCommand(WM_APIID_ENABLE, 3, (u32)(p->WM7), (u32)(p->status), (u32)(p->fifo7to9));
        if (result != WM_ERRCODE_SUCCESS)
            return result;
    }
    return WM_ERRCODE_OPERATING;
}

WMErrCode WM_Disable(WMCallbackFunc callback) {
    WMErrCode result;

    result = WM_CheckStateEx(1, WM_STATE_STOP);
    if (result != WM_ERRCODE_SUCCESS)
        return result;
    WM_SetCallbackTable(WM_APIID_DISABLE, callback);
    result = WM_SendCommand(WM_APIID_DISABLE, 0);
    if (result != WM_ERRCODE_SUCCESS)
        return result;
    return WM_ERRCODE_OPERATING;
}

WMErrCode WM_PowerOn(WMCallbackFunc callback) {
    WMErrCode result;

    result = WM_CheckStateEx(1, WM_STATE_STOP);
    if (result != WM_ERRCODE_SUCCESS)
        return result;
    WM_SetCallbackTable(WM_APIID_POWER_ON, callback);
    result = WM_SendCommand(WM_APIID_POWER_ON, 0);
    if (result != WM_ERRCODE_SUCCESS)
        return result;
    return WM_ERRCODE_OPERATING;
}

WMErrCode WM_PowerOff(WMCallbackFunc callback) {
    WMErrCode result;

    result = WM_CheckStateEx(1, WM_STATE_IDLE);
    if (result != WM_ERRCODE_SUCCESS)
        return result;
    WM_SetCallbackTable(WM_APIID_POWER_OFF, callback);
    result = WM_SendCommand(WM_APIID_POWER_OFF, 0);
    if (result != WM_ERRCODE_SUCCESS)
        return result;
    return WM_ERRCODE_OPERATING;
}

WMErrCode WM_Initialize(void *wmSysBuf, WMCallbackFunc callback, u16 dmaNo) {
    WMErrCode result;

    result = WM_Init(wmSysBuf, dmaNo);
    if (result != WM_ERRCODE_SUCCESS)
        return result;
    WM_SetCallbackTable(WM_APIID_INITIALIZE, callback);
    {
        WMArm9Buf *p = WM_GetSystemWork();

        result = WM_SendCommand(WM_APIID_INITIALIZE, 3, (u32)(p->WM7), (u32)(p->status),
                                (u32)(p->fifo7to9));
        if (result != WM_ERRCODE_SUCCESS)
            return result;
    }
    return WM_ERRCODE_OPERATING;
}

WMErrCode WM_Reset(WMCallbackFunc callback) {
    WMErrCode result;

    result = WMi_CheckIdle();
    if (result != WM_ERRCODE_SUCCESS)
        return result;
    WM_SetCallbackTable(WM_APIID_RESET, callback);
    result = WM_SendCommand(WM_APIID_RESET, 0);
    if (result != WM_ERRCODE_SUCCESS)
        return result;
    return WM_ERRCODE_OPERATING;
}

WMErrCode WM_End(WMCallbackFunc callback) {
    WMErrCode result;

    result = WM_CheckStateEx(1, WM_STATE_IDLE);
    if (result != WM_ERRCODE_SUCCESS)
        return result;
    WM_SetCallbackTable(WM_APIID_END, callback);
    result = WM_SendCommand(WM_APIID_END, 0);
    if (result != WM_ERRCODE_SUCCESS)
        return result;
    return WM_ERRCODE_OPERATING;
}

WMErrCode WM_SetParentParameter(WMCallbackFunc callback, const WMParentParam *pparaBuf) {
    WMErrCode result;

    result = WM_CheckStateEx(1, WM_STATE_IDLE);
    if (result != WM_ERRCODE_SUCCESS)
        return result;
    if (pparaBuf == NULL)
        return WM_ERRCODE_INVALID_PARAM;
    if (pparaBuf->userGameInfoLength > 0) {
        if (pparaBuf->userGameInfo == NULL)
            return WM_ERRCODE_INVALID_PARAM;
    }
    if ((pparaBuf->parentMaxSize +
             (pparaBuf->KS_Flag ? WM_SIZE_KS_PARENT_DATA + WM_SIZE_MP_PARENT_PADDING : 0) >
         WM_SIZE_MP_DATA_MAX) ||
        (pparaBuf->childMaxSize +
             (pparaBuf->KS_Flag ? WM_SIZE_KS_CHILD_DATA + WM_SIZE_MP_CHILD_PADDING : 0) >
         WM_SIZE_MP_DATA_MAX))
        return WM_ERRCODE_INVALID_PARAM;
    WmCheckParentParameter(pparaBuf);
    WM_SetCallbackTable(WM_APIID_SET_P_PARAM, callback);
    DC_StoreRange((void *)pparaBuf, sizeof(WMParentParam));
    if (pparaBuf->userGameInfoLength > 0)
        DC_StoreRange(pparaBuf->userGameInfo, pparaBuf->userGameInfoLength);
    result = WM_SendCommand(WM_APIID_SET_P_PARAM, 1, (u32)pparaBuf);
    if (result != WM_ERRCODE_SUCCESS)
        return result;
    return WM_ERRCODE_OPERATING;
}

static BOOL WmCheckParentParameter(const WMParentParam *param) {
    if (param->userGameInfoLength > WM_SIZE_USER_GAMEINFO)
        return FALSE;
    if ((param->beaconPeriod < WM_BEACON_PERIOD_MIN) || (param->beaconPeriod > WM_BEACON_PERIOD_MAX))
        return FALSE;
    if ((param->channel < WM_CHANNEL_MIN) || (param->channel > WM_CHANNEL_MAX))
        return FALSE;
    if ((WM_PARENT_BUF_FIXED + (param->parentMaxSize + WM_PARENT_BUF_OVERHEAD) * 4) +
            param->maxEntry * (WM_CHILD_BUF_FIXED + (param->childMaxSize + WM_CHILD_BUF_OVERHEAD) * 4) >
        WM_BUF_LIMIT)
        return FALSE;
    return TRUE;
}

WMErrCode WM_StartParent(WMCallbackFunc callback) {
    WMErrCode result;

    result = WM_CheckStateEx(1, WM_STATE_IDLE);
    if (result != WM_ERRCODE_SUCCESS)
        return result;
    WM_SetCallbackTable(WM_APIID_START_PARENT, callback);
    result = WM_SendCommand(WM_APIID_START_PARENT, 0);
    if (result != WM_ERRCODE_SUCCESS)
        return result;
    return WM_ERRCODE_OPERATING;
}

WMErrCode WM_StartScan(WMCallbackFunc callback, const WMScanParam *param) {
    WMErrCode result;

    result = WM_CheckStateEx(3, WM_STATE_IDLE, WM_STATE_CLASS1, WM_STATE_SCAN);
    if (result != WM_ERRCODE_SUCCESS)
        return result;
    if (param == NULL)
        return WM_ERRCODE_INVALID_PARAM;
    if (param->scanBuf == NULL)
        return WM_ERRCODE_INVALID_PARAM;
    if ((param->channel < WM_CHANNEL_MIN) || (param->channel > WM_CHANNEL_MAX))
        return WM_ERRCODE_INVALID_PARAM;
    DC_StoreRange((void *)param, sizeof(WMScanParam));
    WM_SetCallbackTable(WM_APIID_START_SCAN, callback);
    {
        WMStartScanReq *req = (WMStartScanReq *)WM_GetSystemWork()->fifo9to7;

        req->apiid = WM_APIID_START_SCAN;
        req->channel = param->channel;
        req->scanBuf = param->scanBuf;
        req->maxChannelTime = param->maxChannelTime;
        req->bssid[0] = param->bssid[0];
        req->bssid[1] = param->bssid[1];
        req->bssid[2] = param->bssid[2];
        result = WM_SendCommand(WM_APIID_START_SCAN, 0);
        if (result != WM_ERRCODE_SUCCESS)
            return result;
    }
    return WM_ERRCODE_OPERATING;
}

WMErrCode WM_StartConnect(WMCallbackFunc callback, const WMBssDesc *pInfo, const u8 *ssid) {
    WMErrCode result;

    result = WM_CheckStateEx(1, WM_STATE_IDLE);
    if (result != WM_ERRCODE_SUCCESS)
        return result;
    if (pInfo == NULL)
        return WM_ERRCODE_INVALID_PARAM;
    DC_StoreRange((void *)pInfo, sizeof(WMBssDesc));
    WM_SetCallbackTable(WM_APIID_START_CONNECT, callback);
    {
        WMStartConnectReq *req = (WMStartConnectReq *)WM_GetSystemWork()->fifo9to7;

        req->apiid = WM_APIID_START_CONNECT;
        req->pInfo = (WMBssDesc *)pInfo;
        if (ssid != NULL) {
            MI_CpuCopy8(ssid, req->ssid, WM_SIZE_CHILD_SSID);
        } else {
            MI_CpuClear8(req->ssid, WM_SIZE_CHILD_SSID);
        }
        result = WM_SendCommand(WM_APIID_START_CONNECT, 0);
        if (result != WM_ERRCODE_SUCCESS)
            return result;
    }
    return WM_ERRCODE_OPERATING;
}

WMErrCode WM_Disconnect(WMCallbackFunc callback, u16 aid) {
    WMErrCode result;
    WMArm9Buf *p = WM_GetSystemWork();

    result = WM_CheckStateEx(5, WM_STATE_PARENT, WM_STATE_MP_PARENT, WM_STATE_CHILD,
                             WM_STATE_MP_CHILD, WM_STATE_DCF_CHILD);
    if (result != WM_ERRCODE_SUCCESS)
        return result;
    if ((p->status->state == WM_STATE_PARENT) || (p->status->state == WM_STATE_MP_PARENT)) {
        if ((aid < 1) || (aid > WM_NUM_MAX_CHILD))
            return WM_ERRCODE_INVALID_PARAM;
        DC_InvalidateRange(&(p->status->child_bitmap), sizeof(u16));
        if (!(p->status->child_bitmap & (0x0001 << aid)))
            return WM_ERRCODE_NO_CHILD;
    } else {
        if (aid != 0)
            return WM_ERRCODE_INVALID_PARAM;
    }
    WM_SetCallbackTable(WM_APIID_DISCONNECT, callback);
    result = WM_SendCommand(WM_APIID_DISCONNECT, 1, (u32)(0x0001 << aid));
    if (result != WM_ERRCODE_SUCCESS)
        return result;
    return WM_ERRCODE_OPERATING;
}
