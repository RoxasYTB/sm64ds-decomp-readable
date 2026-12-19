#include "base_types.h"
#include "nitro/os/os_cache_ops.h"
#include "nitro/mi/mi_memory_ops.h"
#include "nitro/wm/wm_functions.h"
#include "nitro/wm/wm_internal_views.h"

#define NULL 0

#define WM_SIZE_USER_GAMEINFO 0x70
#define WM_SIZE_TEMP_USR_GAME_INFO_BUF 128

typedef struct WMMeasureChannelReq {
    u16 apiid;
    u16 cca_mode;
    u16 ed_threshold;
    u16 channel;
    u16 measure_time;
} WMMeasureChannelReq;

static u32 s_user_game_info_tmp[WM_SIZE_TEMP_USR_GAME_INFO_BUF / sizeof(u32)];

WMErrCode WM_SetGameInfo(
        WMCallbackFunc handler,
        const u16* userGameInfo,
        u16 user_game_info_size,
        u16 ggid0,
        u16 ggid1,
        u16 tgid,
        u8 attr
)
{
    WMErrCode outcome;

    outcome = WM_CheckStateEx(2, WM_STATE_PARENT, WM_STATE_MP_PARENT);
    if (outcome != WM_ERRCODE_SUCCESS)
        return outcome;
    if (userGameInfo == NULL)
        return WM_ERRCODE_INVALID_PARAM;
    if (user_game_info_size > WM_SIZE_USER_GAMEINFO)
        return WM_ERRCODE_INVALID_PARAM;
    MI_CpuCopy32(userGameInfo, s_user_game_info_tmp, user_game_info_size);
    DC_StoreRange((void*)s_user_game_info_tmp, user_game_info_size);
    WM_SetCallbackTable(WM_APIID_SET_GAMEINFO, handler);
    outcome = WM_SendCommand(
            WM_APIID_SET_GAMEINFO,
            6,
            (u32)s_user_game_info_tmp,
            (u32)user_game_info_size,
            (u32)ggid0,
            (u32)ggid1,
            (u32)tgid,
            (u32)attr
    );
    if (outcome != WM_ERRCODE_SUCCESS)
        return outcome;
    return WM_ERRCODE_OPERATING;
}

WMErrCode WM_SetBeaconIndication(WMCallbackFunc handler, u16 flag_value)
{
    WMErrCode outcome;

    outcome = WMi_CheckIdle();
    if (outcome != WM_ERRCODE_SUCCESS)
        return outcome;
    if ((0 != flag_value) && (1 != flag_value))
        return WM_ERRCODE_INVALID_PARAM;
    WM_SetCallbackTable(WM_APIID_SET_BEACON_IND, handler);
    outcome = WM_SendCommand(WM_APIID_SET_BEACON_IND, 1, (u32)flag_value);
    if (outcome != WM_ERRCODE_SUCCESS)
        return outcome;
    return WM_ERRCODE_OPERATING;
}

WMErrCode WM_SetLifeTime(WMCallbackFunc handler, u16 table_number, u16 cam_life_time, u16 frame_life_time)
{
    WMErrCode outcome;

    outcome = WMi_CheckIdle();
    if (outcome != WM_ERRCODE_SUCCESS)
        return outcome;
    WM_SetCallbackTable(WM_APIID_SET_LIFETIME, handler);
    outcome = WM_SendCommand(
            WM_APIID_SET_LIFETIME, 3, (u32)table_number, (u32)cam_life_time, (u32)frame_life_time
    );
    if (outcome != WM_ERRCODE_SUCCESS)
        return outcome;
    return WM_ERRCODE_OPERATING;
}

WMErrCode
WM_MeasureChannel(WMCallbackFunc handler, u16 cca_mode, u16 ed_threshold, u16 channel, u16 measure_time)
{
    WMErrCode outcome;
    WMArm9Buf* p = WM_GetSystemWork();

    outcome = WM_CheckStateEx(1, WM_STATE_IDLE);
    if (outcome != WM_ERRCODE_SUCCESS)
        return outcome;
    WM_SetCallbackTable(WM_APIID_MEASURE_CHANNEL, handler);
    {
        WMMeasureChannelReq* req = (WMMeasureChannelReq*)p->fifo9to7;

        req->apiid = WM_APIID_MEASURE_CHANNEL;
        req->cca_mode = cca_mode;
        req->ed_threshold = ed_threshold;
        req->channel = channel;
        req->measure_time = measure_time;
        outcome = WM_SendCommand(WM_APIID_MEASURE_CHANNEL, 0);
        if (outcome != WM_ERRCODE_SUCCESS)
            return outcome;
    }
    return WM_ERRCODE_OPERATING;
}
