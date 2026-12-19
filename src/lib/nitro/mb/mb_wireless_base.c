#include "base_types.h"
#include "nitro/os/os_cache_ops.h"
#include "nitro/os/os_cpu_mode.h"
#include "nitro/os/os_irq_vblank.h"
#include "nitro/wm/wm_functions.h"
#include "nitro/wm/wm_work_area.h"
#include "nitro/mb/mb_host_state.h"
#include "nitro/mb/mb_internal_views.h"
#include "nitro/mb/mb_wireless_base.h"
#include "nitro/wm/wm_internal_views.h"
#include "nitro/mi/mi_memory_ops.h"
#include "nitro/mi/mi_dma_transfer.h"

#include "nitro/mb/mb_callbacks.h"
#include "nitro/mb/mb_shared.h"

#define MB_CHILD_REQ_HEADER_SIZE 2
#define MB_ENTRY_REQUEST_SIZE    30
#define MB_SCAN_TIME_MAX         10
#define MB_MP_WAIT_NOT_CONTINUOUS 1000
#define MB_SEND_MODE_PARENT 1
#define MB_SEND_MODE_CHILD  2

#define MB_NUM_CHANNELS          16
#define MB_MAX_PARENTS           16
#define MB_PARENT_RECORD_SIZE    0xc0
#define MB_SCAN_RECORD_SIZE      0xb8
#define MB_MAC_SIZE              6
#define MB_USER_NAME_LEN         10
#define MB_GAME_NAME_LEN         16
#define MB_PARENT_MAX_SIZE_DEFAULT 0x100
#define MB_CHILD_MAX_SIZE_DEFAULT  8
#define MB_MAX_CHILDREN          15
#define MB_LIFETIME_ALL_ENTRIES  0xFFFF
#define MB_SCAN_CHANNEL_TIME     200
#define MB_BSSID_BROADCAST       0xffff
#define MB_WORK_ALIGN            32

extern u16 s_dma_no;
extern WmContext* s_wm_work;
extern WMScanParam s_scan_param;

extern u16 sDefaultGameName[];
int sMinParentSendSize = 6;
u16* sGameNameReadPtr = sDefaultGameName;
u16 sDefaultGameName[] = { 'm', 'u', 'l', 't', 'i', 'b', 'o', 'o', 't', 0 };

#define MATH_ROUNDUP(x, base) (((x) + ((base) - 1)) & ~((base) - 1))

#define SCAN_PARAM (&s_scan_param)

typedef struct {
    u16 w[0x40];
} GameInfo;

extern void OS_GetMacAddress(unsigned char* macAddress);

extern void MB_InitSendGameInfoStatus(void);

void MBi_CheckWmErrcode(int apiid, int errcode);
int MBi_CommEnd(void);
void MBi_SetMaxScanTime(u16 time);

int change_scan_channel(WMScanParam* parameter)
{
    int allowed = WM_GetAllowedChannel();
    u16 channel, index;
    if (allowed == 0) {
        return 0;
    }
    channel = parameter->channel;
    index = 0;
    do {
        if ((allowed & (1 << (channel - 1))) && parameter->channel != channel) {
            parameter->channel = channel;
            break;
        }
        index++;
        channel = channel == MB_NUM_CHANNELS ? 1 : channel + 1;
    } while (index < MB_NUM_CHANNELS);
    return 1;
}

int MBi_IsSendEnabled(void)
{
    int ready = 0;
    int idle_value = 0;
    int running = 0;

    if (s_wm_work->mpStarted == 1 && s_wm_work->mpSending == 0) {
        running = 1;
    }
    if (running && s_wm_work->resetting == 0) {
        idle_value = 1;
    }
    if (idle_value && s_wm_work->childBitmap != 0) {
        ready = 1;
    }
    return ready;
}

void MBi_ParentCallback(void* arg)
{
    WMCallback* cb = (WMCallback*)arg;

    switch (cb->apiid) {
        case WM_APIID_INITIALIZE:
            if (cb->errcode == WM_ERRCODE_SUCCESS) {
                MBi_CheckWmErrcode(WM_APIID_READ_STATUS, WM_ReadStatus(&s_wm_work->status));
                MBi_CheckWmErrcode(WM_APIID_INDICATION, WM_SetIndCallback(MBi_ParentCallback));
                MBi_CheckWmErrcode(
                        WM_APIID_SET_LIFETIME,
                        WM_SetLifeTime(MBi_ParentCallback, MB_LIFETIME_ALL_ENTRIES, 40, 5)
                );
                return;
            }
            s_wm_work->userCallback(MB_CALLBACK_ERROR, arg);
            return;

        case WM_APIID_SET_LIFETIME:
            if (cb->errcode == WM_ERRCODE_SUCCESS) {
                MBi_CheckWmErrcode(
                        WM_APIID_SET_P_PARAM, WM_SetParentParameter(MBi_ParentCallback, &s_wm_work->parentParam)
                );
                return;
            }
            s_wm_work->userCallback(MB_CALLBACK_ERROR, arg);
            return;

        case WM_APIID_SET_P_PARAM:
            s_wm_work->userCallback(MB_CALLBACK_INIT_COMPLETE, arg);
            MBi_CheckWmErrcode(WM_APIID_SET_BEACON_IND, WM_SetBeaconIndication(MBi_ParentCallback, 1));
            return;

        case WM_APIID_SET_BEACON_IND:
            if (cb->errcode == WM_ERRCODE_SUCCESS) {
                MBi_CheckWmErrcode(WM_APIID_START_PARENT, WM_StartParent(MBi_ParentCallback));
                return;
            }
            s_wm_work->userCallback(MB_CALLBACK_ERROR, arg);
            return;

        case WM_APIID_START_PARENT:
            if (cb->errcode == WM_ERRCODE_SUCCESS) {
                switch (((WmParentStartedArg*)arg)->state) {
                    case WM_STATECODE_PARENT_START:
                        return;
                    case WM_STATECODE_CONNECTED:
                        MBi_CheckWmErrcode(WM_APIID_READ_STATUS, WM_ReadStatus(&s_wm_work->status));
                        s_wm_work->childBitmap = s_wm_work->status.child_bitmap;
                        s_wm_work->userCallback(0, arg);
                        if (s_wm_work->status.mp_flag == 0) {
                            MB_CommPWork* mb = pPwork;
                            if (mb->common.start_mp_busy == 0) {
                                int mp_freq = 1;
                                mb->common.start_mp_busy = 1;
                                if (s_wm_work->mpContinuous != 0) {
                                    mp_freq = 0;
                                }
                                MBi_CheckWmErrcode(
                                        WM_APIID_START_MP,
                                        WM_StartMPEx(
                                                MBi_ParentCallback,
                                                (u16*)s_wm_work->recv_buf,
                                                s_wm_work->recvBufSize,
                                                (u16*)s_wm_work->sendBuf,
                                                s_wm_work->sendBufSize,
                                                mp_freq,
                                                0,
                                                0,
                                                0,
                                                1,
                                                1
                                        )
                                );
                                return;
                            }
                        }
                        if (MBi_IsSendEnabled() == 0) {
                            return;
                        }
                        s_wm_work->userCallback(MB_CALLBACK_MP_SEND_ENABLE, 0);
                        return;
                    case WM_STATECODE_DISCONNECTED:
                        MBi_CheckWmErrcode(WM_APIID_READ_STATUS, WM_ReadStatus(&s_wm_work->status));
                        s_wm_work->childBitmap = s_wm_work->status.child_bitmap;
                        s_wm_work->userCallback(1, arg);
                        return;
                    case WM_STATECODE_BEACON_SENT:
                        s_wm_work->userCallback(MB_CALLBACK_BEACON_SENT, arg);
                        return;
                    default:
                        s_wm_work->userCallback(MB_CALLBACK_ERROR, arg);
                        return;
                }
            } else {
                s_wm_work->userCallback(MB_CALLBACK_ERROR, arg);
                return;
            }

        case WM_APIID_START_MP:
            s_mb_context->start_mp_busy = 0;
            switch (((WMStartMPCallback*)arg)->state) {
                case WM_STATECODE_MP_START:
                    s_wm_work->mpStarted = 1;
                    s_wm_work->userCallback(MB_CALLBACK_MP_SEND_ENABLE, 0);
                    return;
                case WM_STATECODE_MPEND_IND:
                    s_wm_work->userCallback(MB_CALLBACK_MP_PARENT_RECV, ((WMStartMPCallback*)arg)->recv_buf);
                    return;
                default:
                    s_wm_work->userCallback(MB_CALLBACK_ERROR, arg);
                    return;
            }

        case WM_APIID_SET_MP_DATA:
            s_wm_work->mpSending = 0;
            {
                u16 err = cb->errcode;
                if (err == WM_ERRCODE_SUCCESS) {
                    s_wm_work->userCallback(MB_CALLBACK_MP_PARENT_SENT, arg);
                    s_wm_work->userCallback(MB_CALLBACK_MP_SEND_ENABLE, 0);
                    return;
                }
                if (err == WM_ERRCODE_SEND_QUEUE_FULL) {
                    s_wm_work->userCallback(MB_CALLBACK_MP_PARENT_QUEUE_FULL, arg);
                    return;
                }
                s_wm_work->userCallback(MB_CALLBACK_MP_PARENT_SEND_FAILED, arg);
                s_wm_work->userCallback(MB_CALLBACK_MP_SEND_ENABLE, 0);
                return;
            }

        case WM_APIID_RESET:
            if (cb->errcode == WM_ERRCODE_SUCCESS) {
                MBi_CheckWmErrcode(WM_APIID_END, WM_End(MBi_ParentCallback));
                return;
            }
            s_wm_work->resetting = 0;
            s_wm_work->userCallback(MB_CALLBACK_ERROR, arg);
            return;

        case WM_APIID_END:
            if (cb->errcode == WM_ERRCODE_SUCCESS) {
                s_wm_work->initialized = 0;
                s_mb_context->isMbInitialized = 0;
                s_wm_work->userCallback(MB_CALLBACK_END_COMPLETE, arg);
                return;
            }
            s_wm_work->resetting = 0;
            s_wm_work->userCallback(MB_CALLBACK_ERROR, arg);
            return;

        case WM_APIID_DISCONNECT:
            if (cb->errcode != WM_ERRCODE_SUCCESS) {
                return;
            }
            MBi_CheckWmErrcode(WM_APIID_READ_STATUS, WM_ReadStatus(&s_wm_work->status));
            s_wm_work->childBitmap = s_wm_work->status.child_bitmap;
            return;

        case WM_APIID_START_KS:
            if (MBi_IsSendEnabled() == 0) {
                return;
            }
            s_wm_work->userCallback(MB_CALLBACK_MP_SEND_ENABLE, 0);
            return;

        case WM_APIID_INDICATION:
            switch (((WMIndCallback*)arg)->state) {
                case WM_STATECODE_BEACON_RECV:
                    s_wm_work->userCallback(MB_CALLBACK_BEACON_RECV, arg);
                    return;
                case WM_STATECODE_DISASSOCIATE:
                    s_wm_work->userCallback(MB_CALLBACK_DISASSOCIATED, arg);
                    return;
                case WM_STATECODE_REASSOCIATE:
                    s_wm_work->userCallback(MB_CALLBACK_REASSOCIATED, arg);
                    return;
                case WM_STATECODE_AUTHENTICATE:
                    s_wm_work->userCallback(MB_CALLBACK_AUTHENTICATED, arg);
                    return;
            }
            break;

        default:
            s_wm_work->userCallback(MB_CALLBACK_ERROR, arg);
            return;
    }
}

void MBi_ChildPortCallback(void* arg)
{
    WMPortRecvCallback* cb = (WMPortRecvCallback*)arg;

    if (cb->errcode == WM_ERRCODE_SUCCESS) {
        switch (cb->state) {
            case WM_STATECODE_CONNECTED:
                break;
            case WM_STATECODE_DISCONNECTED:
                break;
            case WM_STATECODE_PORT_RECV:
                s_wm_work->userCallback(MB_CALLBACK_MP_CHILD_RECV, arg);
                break;
        }
    }
}

static inline void record_scanned_parent(WmContext* const w, WmScanStartedArg* const cb)
{
    WmParentEntry* tbl = w->parents;
    int index;
    for (index = 0; index < w->parentCount; index++) {
        if (cb->macAddress[0] == tbl[index].scan.macAddress[0] && cb->macAddress[1] == tbl[index].scan.macAddress[1]
            && cb->macAddress[2] == tbl[index].scan.macAddress[2]) {
            tbl[index].scan.gameInfoLength = cb->gameInfoLength;
            *(GameInfo*)tbl[index].scan.gameInfo = *(GameInfo*)cb->gameInfo;
            DC_InvalidateRange(&w->parents[index], MB_PARENT_RECORD_SIZE);
            MI_DmaCopy16(s_dma_no, &w->scan_buf, &w->parents[index], MB_PARENT_RECORD_SIZE);
            w->lastParentIndex = index;
            return;
        }
    }
    if (index < MB_MAX_PARENTS) {
        w->parentCount = index + 1;
        MI_CpuCopy16(cb, &tbl[index].scan, MB_SCAN_RECORD_SIZE);
        DC_InvalidateRange(&w->parents[index], MB_PARENT_RECORD_SIZE);
        MI_DmaCopy16(s_dma_no, &w->scan_buf, &w->parents[index], MB_PARENT_RECORD_SIZE);
        w->lastParentIndex = index;
    }
}

void MBi_ChildCallback(void* arg)
{
    WMCallback* cb = (WMCallback*)arg;
    WmContext* const w = s_wm_work;

    if (w->resetting != 0) {
        if (cb->apiid == WM_APIID_RESET) {
            if (cb->errcode == WM_ERRCODE_SUCCESS) {
                MBi_CheckWmErrcode(WM_APIID_END, WM_End(MBi_ChildCallback));
                return;
            }
            w->resetting = 0;
            w->userCallback(MB_CALLBACK_ERROR, arg);
            return;
        }
        if (cb->apiid != WM_APIID_END)
            return;
        if (cb->errcode == WM_ERRCODE_SUCCESS) {
            w->initialized = 0;
            s_mb_context->isMbInitialized = 0;
            w->userCallback(MB_CALLBACK_END_COMPLETE, arg);
            return;
        }
        w->resetting = 0;
        w->userCallback(MB_CALLBACK_ERROR, arg);
        return;
    }

    switch (cb->apiid) {
        case WM_APIID_INITIALIZE:
            if (cb->errcode == WM_ERRCODE_SUCCESS) {
                w->userCallback(MB_CALLBACK_INIT_COMPLETE, arg);
                MBi_CheckWmErrcode(WM_APIID_READ_STATUS, WM_ReadStatus(&w->status));
                MBi_CheckWmErrcode(
                        WM_APIID_SET_LIFETIME,
                        WM_SetLifeTime(MBi_ChildCallback, MB_LIFETIME_ALL_ENTRIES, 40, 5)
                );
                return;
            }
            w->userCallback(MB_CALLBACK_ERROR, arg);
            return;

        case WM_APIID_SET_LIFETIME:
            if (cb->errcode == WM_ERRCODE_SUCCESS) {
                SCAN_PARAM->scan_buf = &w->scan_buf;
                if (SCAN_PARAM->channel == 0)
                    SCAN_PARAM->channel = 1;
                if (SCAN_PARAM->max_channel_time == 0)
                    SCAN_PARAM->max_channel_time = MB_SCAN_CHANNEL_TIME;
                SCAN_PARAM->bssid[0] = MB_BSSID_BROADCAST;
                SCAN_PARAM->bssid[1] = MB_BSSID_BROADCAST;
                SCAN_PARAM->bssid[2] = MB_BSSID_BROADCAST;
                w->scanContinue = 1;
                w->scanNextChannel = 1;
                MBi_CheckWmErrcode(WM_APIID_START_SCAN, WM_StartScan(MBi_ChildCallback, SCAN_PARAM));
                return;
            }
            w->userCallback(MB_CALLBACK_ERROR, arg);
            return;

        case WM_APIID_START_SCAN:
            if (cb->errcode == WM_ERRCODE_SUCCESS) {
                switch (((WmScanStartedArg*)arg)->state) {
                    case WM_STATECODE_SCAN_START:
                        return;
                    case WM_STATECODE_PARENT_FOUND:
                        record_scanned_parent(w, (WmScanStartedArg*)arg);
                        w->userCallback(MB_CALLBACK_PARENT_FOUND, arg);
                        if (w->scanContinue == 0)
                            return;
                        if (w->scanNextChannel != 0 && change_scan_channel(SCAN_PARAM) == 0)
                            MBi_CheckWmErrcode(WM_APIID_END, MBi_CommEnd());
                        MBi_CheckWmErrcode(WM_APIID_START_SCAN, WM_StartScan(MBi_ChildCallback, SCAN_PARAM));
                        return;
                    case WM_STATECODE_PARENT_NOT_FOUND:
                        w->userCallback(MB_CALLBACK_PARENT_NOT_FOUND, arg);
                        if (w->scanContinue == 0)
                            return;
                        if (w->scanNextChannel != 0 && change_scan_channel(SCAN_PARAM) == 0)
                            MBi_CheckWmErrcode(WM_APIID_END, MBi_CommEnd());
                        MBi_CheckWmErrcode(WM_APIID_START_SCAN, WM_StartScan(MBi_ChildCallback, SCAN_PARAM));
                        return;
                    default:
                        w->userCallback(MB_CALLBACK_ERROR, arg);
                        return;
                }
            } else {
                w->userCallback(MB_CALLBACK_ERROR, arg);
            }
            return;

        case WM_APIID_END_SCAN:
            if (cb->errcode == WM_ERRCODE_SUCCESS) {
                MBi_CheckWmErrcode(
                        WM_APIID_START_CONNECT, WM_StartConnect(MBi_ChildCallback, w->connectBssDesc, 0)
                );
                return;
            }
            w->userCallback(MB_CALLBACK_ERROR, arg);
            return;

        case WM_APIID_START_CONNECT:
            if (cb->errcode == WM_ERRCODE_SUCCESS) {
                switch (((WmConnectStartedArg*)arg)->state) {
                    case WM_STATECODE_CONNECT_START:
                        return;
                    case WM_STATECODE_CONNECTED:
                        w->aid = ((WmConnectStartedArg*)arg)->aid;
                        w->userCallback(MB_CALLBACK_CONNECTED_TO_PARENT, arg);
                        w->childBitmap = 1;
                        if (WM_SetPortCallback(1, MBi_ChildPortCallback, 0) != WM_ERRCODE_SUCCESS)
                            return;
                        MBi_CheckWmErrcode(
                                WM_APIID_START_MP,
                                WM_StartMPEx(
                                        MBi_ChildCallback,
                                        (u16*)w->recv_buf,
                                        w->recvBufSize,
                                        (u16*)w->sendBuf,
                                        w->sendBufSize,
                                        (w->mpContinuous == 0 ? 1 : 0),
                                        0,
                                        0,
                                        0,
                                        1,
                                        1
                                )
                        );
                        return;
                    case WM_STATECODE_DISCONNECTED:
                        w->userCallback(MB_CALLBACK_DISCONNECTED_FROM_PARENT, arg);
                        w->childBitmap = 0;
                        return;
                    default:
                        w->userCallback(MB_CALLBACK_ERROR, arg);
                        return;
                }
            } else {
                w->parentCount = 0;
                w->userCallback(MB_CALLBACK_CONNECT_FAILED, arg);
            }
            return;

        case WM_APIID_START_MP:
            switch (((WMStartMPCallback*)arg)->state) {
                case WM_STATECODE_MP_START:
                    w->mpStarted = 1;
                    if (MBi_IsSendEnabled() == 0)
                        return;
                    w->userCallback(MB_CALLBACK_MP_SEND_ENABLE, 0);
                    return;
                case WM_STATECODE_MP_IND:
                    return;
                case WM_STATECODE_MPACK_IND:
                    return;
                default:
                    w->userCallback(MB_CALLBACK_ERROR, arg);
                    return;
            }

        case WM_APIID_SET_MP_DATA:
            w->mpSending = 0;
            if (cb->errcode == WM_ERRCODE_SUCCESS)
                w->userCallback(MB_CALLBACK_MP_CHILD_SENT, arg);
            else if (cb->errcode == WM_ERRCODE_TIMEOUT)
                w->userCallback(MB_CALLBACK_MP_CHILD_SEND_TIMEOUT, arg);
            else
                w->userCallback(MB_CALLBACK_MP_CHILD_SEND_FAILED, arg);
            w->userCallback(MB_CALLBACK_MP_SEND_ENABLE, 0);
            return;

        case WM_APIID_START_KS:
            if (MBi_IsSendEnabled() == 0)
                return;
            w->userCallback(MB_CALLBACK_MP_SEND_ENABLE, 0);
            return;

        case WM_APIID_INDICATION:
            return;

        default:
            w->userCallback(MB_CALLBACK_ERROR, arg);
            return;
    }
}

int MBi_GetBeaconPeriodDispersion(void)
{
    u8 mac[MB_MAC_SIZE];
    u32 sum;
    int index;

    OS_GetMacAddress(mac);
    for (index = 0, sum = 0; index < MB_MAC_SIZE; index++) {
        sum += mac[index];
    }
    return ((sum + OS_GetVBlankCount()) * 7 % 20);
}

int MB_Init(void* work, const MBUserInfo* user, int ggid0, int ggid1, u16 tgid, int dma)
{
    volatile unsigned short fill_s;
    volatile int fill_i;

    WmContext* wm;
    MB_CommPWork* mb;
    OSIntrMode saved_irq;
    if ((s_mb_context != 0) && (s_mb_context->isMbInitialized != 0)) {
        return MB_ERRCODE_INVALID_STATE;
    }
    wm = (WmContext*)MATH_ROUNDUP((u32)work, MB_WORK_ALIGN);
    mb = (MB_CommPWork*)MATH_ROUNDUP((int)wm + sizeof(WmContext), MB_WORK_ALIGN);
    saved_irq = OS_DisableInterrupts();
    fill_i = 0;
    s_dma_no = dma;
    s_wm_work = wm;
    s_mb_context = &mb->common;
    MI_CpuFill32(wm, fill_i, sizeof(WmContext));
    fill_s = 0;
    MI_CpuFill16(mb, fill_s, sizeof(MB_CommCommonWork));

    {
        int index = 0;
        u16* dst = (u16*)wm->uname;
        u16 c;
        do {
            c = user->name[index];
            if (c == 0) {
                break;
            }
            index++;
            *(dst++) = c;
        } while (index < MB_USER_NAME_LEN);
    }
    {
        u16* dst = (u16*)wm->gname;
        int j = 0;
        do {
            u16* ptr = sGameNameReadPtr;
            if ((*ptr) == 0) {
                break;
            }
            sGameNameReadPtr = ptr + 1;
            j++;
            *(dst++) = *ptr;
        } while (j < MB_GAME_NAME_LEN);
    }
    MI_CpuCopy8(user, &mb->common.user, sizeof(MBUserInfo));
    wm->parentMaxSize = MB_PARENT_MAX_SIZE_DEFAULT;
    wm->childMaxSize = MB_CHILD_MAX_SIZE_DEFAULT;
    wm->sendBufSize = 0;
    wm->recvBufSize = 0;
    wm->mpContinuous = 1;
    wm->sendBuf = (char*)mb->common.sendbuf;
    wm->recv_buf = (char*)mb->common.recvbuf;
    {
        WMParentParam* hdr = &wm->parentParam;
        hdr->CS_Flag = 1;
        hdr->KS_Flag = 0;
        hdr->ggid[0] = ggid0;
        hdr->ggid[1] = ggid1;
        hdr->tgid = tgid;
        hdr->entry_flag = 1;
        hdr->multi_boot_flag = 0;
        hdr->beacon_period = (MBi_GetBeaconPeriodDispersion() + 200);
        hdr->maxEntry = MB_MAX_CHILDREN;
    }
    wm->mpSending = 0;
    wm->initialized = 0;
    mb->common.start_mp_busy = 0;
    OS_RestoreInterrupts(saved_irq);
    mb->common.isMbInitialized = 1;
    return 0;
}

int MBi_IsCommSizeValid(int parentMaxSize, int childMaxSize, int maxEntry)
{
    return 1;
}

int MB_SetParentCommParam(int parentMaxSize, int childMaxSize, int maxEntry)
{
    if (s_wm_work->initialized)
        return 0;
    if (MBi_IsCommSizeValid(parentMaxSize, childMaxSize, maxEntry) == 0)
        return 0;
    s_wm_work->parentParam.maxEntry = maxEntry;
    s_wm_work->parentMaxSize = parentMaxSize;
    s_wm_work->childMaxSize = childMaxSize;
    return 1;
}

int MBi_StartCommon(void)
{
    WmContext* base;
    int ret_value;
    base = s_wm_work;
    base->mpStarted = 0;
    s_wm_work->childBitmap = 0;
    s_wm_work->resetting = 0;
    *(short*)s_wm_work->pad_1e48 = 0;
    MBi_SetMaxScanTime(MB_SCAN_TIME_MAX);
    do {
        ret_value = WM_Initialize(s_wm_work->wmSysBuf, s_wm_work->stateCallback, s_dma_no);
    } while (ret_value == WM_ERRCODE_WM_DISABLE);
    if (ret_value != WM_ERRCODE_OPERATING)
        return WM_ERRCODE_FIFO_ERROR;
    WM_SetIndCallback(s_wm_work->stateCallback);
    s_wm_work->initialized = 1;
    return 0;
}

int MB_StartParent(int channel)
{
    OSIntrMode saved;
    volatile u16 fill0;
    volatile u16 fill1;
    MBCommPStateCallback cb;
    int index;
    int outcome;

    saved = OS_DisableInterrupts();

    s_wm_work->parentParam.channel = channel;

    cb = pPwork->parent_callback;

    fill0 = 0;
    MI_CpuFill16(pPwork->childUser, fill0, sizeof(MB_CommPWork) - sizeof(MB_CommCommonWork));

    MB_CommSetParentStateCallback(cb);

    s_mb_context->block_size_max = s_wm_work->parentMaxSize - MB_COMM_PARENT_HEADER_SIZE;
    s_mb_context->req_data_piece_size = s_wm_work->childMaxSize - MB_CHILD_REQ_HEADER_SIZE;
    s_mb_context->req_data_piece_num = MB_ENTRY_REQUEST_SIZE / (s_wm_work->childMaxSize - MB_CHILD_REQ_HEADER_SIZE);

    for (index = 0; index < MB_MAX_CHILDREN; index++) {
        pPwork->p_comm_state[index] = 0;
        pPwork->fileid_of_child[index] = -1;
    }
    pPwork->file_num = 0;

    fill1 = 0;
    MI_CpuFill16(pPwork->fileinfo, fill1, sizeof(pPwork->fileinfo));

    MI_CpuClear8(pPwork->req2child, sizeof(pPwork->req2child));

    s_wm_work->mode = 1;
    s_wm_work->userCallback = (void (*)(int, void*))MBi_CommParentCallback;
    s_wm_work->stateCallback = MBi_ParentCallback;

    s_wm_work->parentParam.parentMaxSize = s_wm_work->parentMaxSize;
    s_wm_work->sendBufSize = (s_wm_work->parentParam.parentMaxSize + 0x23) & ~0x1f;

    s_wm_work->parentParam.childMaxSize = s_wm_work->childMaxSize;
    s_wm_work->recvBufSize = (((s_wm_work->parentParam.childMaxSize + 0xe) * 15 + 0x29) & ~0x1f) << 1;

    MB_InitSendGameInfoStatus();
    outcome = MBi_StartCommon();

    OS_RestoreInterrupts(saved);

    return outcome;
}

int MBi_CommEnd(void)
{
    WmContext* p = s_wm_work;
    if (p->resetting == 0) {
        int r;
        p->scanContinue = 0;
        s_wm_work->resetting = 1;
        r = WM_Reset(s_wm_work->stateCallback);
        if (r == WM_ERRCODE_OPERATING)
            return 0;
        return r;
    }
    return 1;
}

void MB_End(void)
{
    OSIntrMode saved = OS_DisableInterrupts();
    MBi_CommEnd();
    OS_RestoreInterrupts(saved);
}

int MBi_SetMPData(WMCallbackFunc callback, const u16* send_data, u16 send_data_size, u16 tmptt, u16 pollbmp)
{
    return WM_SetMPDataToPort(callback, send_data, send_data_size, pollbmp, 1, WM_PRIORITY_LOW);
}

int MBi_SendMP(const void* buf, int length, int pollbmp)
{
    WmContext* hdr = s_wm_work;
    u16 byte_size = length;
    u16 pollbitmap = pollbmp;
    int ret_value;
    int wait;
    if ((hdr->mpStarted == 0) || (hdr->resetting == 1)) {
        return 1;
    }
    switch (hdr->mode) {
        case MB_SEND_MODE_PARENT:
            if (byte_size < sMinParentSendSize) {
                byte_size = sMinParentSendSize;
            }
            if (hdr->mpContinuous == 0) {
                wait = MB_MP_WAIT_NOT_CONTINUOUS;
            } else {
                wait = 0;
            }
            ret_value = MBi_SetMPData(hdr->stateCallback, (const u16*)buf, byte_size, wait, pollbitmap);
            if (ret_value == WM_ERRCODE_OPERATING) {
                s_wm_work->mpSending = 1;
            }
            if (ret_value == WM_ERRCODE_OPERATING) {
                ret_value = 0;
            }
            return ret_value;

        case MB_SEND_MODE_CHILD:
            ret_value = MBi_SetMPData(MBi_ChildCallback, (const u16*)buf, byte_size, 0, pollbitmap);
            if (ret_value == WM_ERRCODE_OPERATING) {
                s_wm_work->mpSending = 1;
            }
            if (ret_value == WM_ERRCODE_OPERATING) {
                ret_value = 0;
            }
            return ret_value;

        default:
            return 1;
    }
}

u16 MBi_GetGgidLow(void)
{
    return s_wm_work->parentParam.ggid[0];
}

u16 MBi_GetGgidHigh(void)
{
    return s_wm_work->parentParam.ggid[1];
}

u16 MBi_GetTgid(void)
{
    return s_wm_work->parentParam.tgid;
}

u8 MBi_GetAttribute(void)
{
    return (
            (((s_wm_work->parentParam.entry_flag) ? WM_ATTR_FLAG_ENTRY : 0)
             | ((s_wm_work->parentParam.multi_boot_flag) ? WM_ATTR_FLAG_MB : 0)
             | ((s_wm_work->parentParam.KS_Flag) ? WM_ATTR_FLAG_KS : 0)
             | ((s_wm_work->parentParam.CS_Flag) ? WM_ATTR_FLAG_CS : 0))
    );
}

void MBi_SetMaxScanTime(u16 time)
{
    SCAN_PARAM->max_channel_time = time;
}

int MBi_GetParentMaxSize(void)
{
    return s_wm_work->parentMaxSize;
}

int MBi_IsStarted(void)
{
    return s_wm_work->initialized == 1;
}

void MBi_CheckWmErrcode(int apiid, int errcode)
{
    struct {
        s16 apiid;
        s16 errcode;
    } p;
    if (errcode == WM_ERRCODE_OPERATING)
        return;
    if (errcode == 0)
        return;
    p.apiid = apiid;
    p.errcode = errcode;
    s_wm_work->userCallback(MB_CALLBACK_API_ERROR, &p);
}
