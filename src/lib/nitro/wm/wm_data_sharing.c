#include "base_types.h"
#include "nitro/mi/mi_memory_ops.h"
#include "nitro/os/os_cache_ops.h"
#include "nitro/os/os_cpu_mode.h"
#include "nitro/wm/wm_functions.h"
#include "nitro/wm/wm_internal_views.h"

#define WM_DS_AID_BITS 16
#define WM_DS_CHILD_SEND_INDEX 3
#define WM_DS_CHILD_DATA_HALFWORDS 14

#define WM_DS_SEQ_NONE        0xffff

typedef struct WMPortSendCallback {
    char pad0[2];
    u16 errcode;
    char pad1[0xa - 0x4];
    u16 port;
    char pad2[0x1c - 0xc];
    u16 seqNo;
} WMPortSendCallback;

void wm_ds_set_data_callback(void* arg);
void wm_ds_parent_recv_callback(void* arg);
void wm_ds_child_recv_callback(void* arg);
void wm_ds_receive_data(WMDataSharingInfo* ds_info, int aid, const void* data);
void wm_ds_send_data_set(WMDataSharingInfo* ds_info, int exclude_parent);
u16* wm_get_shared_data_address(WMDataSharingInfo* ds_info, unsigned aidBitmap, u16* receive_buf, int aid);

WMErrCode
WM_StartDataSharing(WMDataSharingInfo* ds_info, u16 port, int aidBitmap, int dataLength, int doubleMode)
{
    u16 child_mask = 1;
    WMArm9Buf* sys;
    WMErrCode r;
    u16 aid;
    u16 count;
    u16 j;
    u16 mbit;
    u16 bits;
    volatile u32 zero;

    sys = WM_GetSystemWork();
    r = WM_CheckStateEx(2, WM_STATE_MP_PARENT, WM_STATE_MP_CHILD);
    if (r != WM_ERRCODE_SUCCESS)
        return r;

    DC_InvalidateRange(&sys->status->mp_flag, sizeof(u32));
    if (sys->status->mp_flag == 0)
        return WM_ERRCODE_ILLEGAL_STATE;

    if (ds_info == 0)
        return WM_ERRCODE_INVALID_PARAM;
    if (port >= WM_NUM_OF_PORT)
        return WM_ERRCODE_INVALID_PARAM;
    if (aidBitmap == 0)
        return WM_ERRCODE_INVALID_PARAM;

    DC_InvalidateRange(&sys->status->aid, sizeof(u16));
    aid = sys->status->aid;
    if (aid == 0) {
        DC_InvalidateRange(&sys->status->mp_readyBitmap, sizeof(u16));
        child_mask = sys->status->mp_readyBitmap;
    }

    zero = 0;
    MI_CpuFillFast(ds_info, zero, sizeof(WMDataSharingInfo));

    ds_info->writeIndex = 0;
    ds_info->send_index = 0;
    ds_info->readIndex = 0;
    ds_info->dataLength = dataLength;
    ds_info->port = port;
    bits = 0;
    ds_info->aidBitmap = bits;

    ds_info->doubleMode = (doubleMode != 0);
    mbit = 1;
    bits = (u16)(aidBitmap | (mbit << aid));
    ds_info->aidBitmap = bits;

    count = 0;
    for (j = 0; j < WM_DS_AID_BITS; j++) {
        if (bits & mbit)
            count++;
        mbit = (u16)(mbit << 1);
    }

    ds_info->stationNumber = count;
    ds_info->dataSetLength = (u16)(dataLength * count);
    if (ds_info->dataSetLength > WM_DS_DATA_SIZE) {
        ds_info->aidBitmap = 0;
        return WM_ERRCODE_INVALID_PARAM;
    }

    ds_info->dataSetLength += WM_DS_HEADER_SIZE;
    ds_info->state = WM_DS_STATE_START;

    if (aid == 0) {
        int i;
        WMDataSet* cur;
        int n;

        for (i = 0; i < WM_DS_DATASET_NUM; i++)
            ds_info->ds[i].aidHeader = (u16)(ds_info->aidBitmap & (child_mask | 1));

        WM_SetPortCallback(port, wm_ds_parent_recv_callback, ds_info);

        cur = ds_info->ds;
        for (n = 0; n < ((ds_info->doubleMode == 1) ? 2 : 1); n++) {
            WMErrCode cr;

            ds_info->writeIndex = (ds_info->writeIndex + 1) % WM_DS_DATASET_NUM;
            cr = WM_SetMPDataToPort(
                    wm_ds_set_data_callback,
                    (u16*)cur,
                    ds_info->dataSetLength,
                    (u16)(ds_info->aidBitmap & child_mask),
                    ds_info->port,
                    WM_PRIORITY_HIGH
            );

            if (cr == WM_ERRCODE_NO_CHILD) {
                ds_info->seqNum[n] = WM_DS_SEQ_NONE;
                ds_info->send_index = (ds_info->send_index + 1) % WM_DS_DATASET_NUM;
            } else if (cr != WM_ERRCODE_SUCCESS && cr != WM_ERRCODE_OPERATING) {
                ds_info->state = WM_DS_STATE_ERROR;
                return WM_ERRCODE_FAILED;
            }

            cur++;
        }
    } else {
        ds_info->send_index = WM_DS_CHILD_SEND_INDEX;
        WM_SetPortCallback(port, wm_ds_child_recv_callback, ds_info);
    }

    return WM_ERRCODE_SUCCESS;
}

WMErrCode WM_StepDataSharing(WMDataSharingInfo* ds_info, const void* send_data, WMDataSet* receive_data)
{
    WMErrCode outcome;
    u16 aid;
    u16 child_mask;
    int did;
    int fp;
    int state;
    WMArm9Buf* p = WM_GetSystemWork();

    outcome = WM_CheckStateEx(2, WM_STATE_MP_PARENT, WM_STATE_MP_CHILD);
    if (outcome != WM_ERRCODE_SUCCESS)
        return outcome;

    DC_InvalidateRange(&p->status->mp_flag, sizeof(u32));
    if (p->status->mp_flag == 0)
        return WM_ERRCODE_ILLEGAL_STATE;

    if (ds_info == 0)
        return WM_ERRCODE_INVALID_PARAM;
    if (send_data == 0)
        return WM_ERRCODE_INVALID_PARAM;
    if (receive_data == 0)
        return WM_ERRCODE_INVALID_PARAM;

    DC_InvalidateRange(&p->status->aid, sizeof(u16));
    aid = p->status->aid;
    if (aid == 0) {
        DC_InvalidateRange(&p->status->mp_readyBitmap, sizeof(u16));
        child_mask = p->status->mp_readyBitmap;
    }

    state = ds_info->state;
    if (state == WM_DS_STATE_ERROR)
        return WM_ERRCODE_FAILED;
    if (state != WM_DS_STATE_START && state != WM_DS_STATE_RETRY_SEND)
        return WM_ERRCODE_ILLEGAL_STATE;

    outcome = WM_ERRCODE_NO_DATASET;

    if (aid == 0) {
        did = 0;
        fp = did;

        if (state == WM_DS_STATE_RETRY_SEND) {
            u16 n;
            WMErrCode cr;
            ds_info->state = WM_DS_STATE_START;
            n = (u16)((ds_info->writeIndex + WM_DS_DATASET_NUM - 1) % WM_DS_DATASET_NUM);
            cr = WM_SetMPDataToPort(
                    wm_ds_set_data_callback,
                    &ds_info->ds[n].aidHeader,
                    ds_info->dataSetLength,
                    (u16)(ds_info->aidBitmap & child_mask),
                    ds_info->port,
                    WM_PRIORITY_HIGH
            );
            if (cr == WM_ERRCODE_NO_CHILD) {
                ds_info->seqNum[n] = WM_DS_SEQ_NONE;
                ds_info->send_index = (u16)((ds_info->send_index + 1) % WM_DS_DATASET_NUM);
            } else if (cr != WM_ERRCODE_SUCCESS && cr != WM_ERRCODE_OPERATING) {
                ds_info->state = WM_DS_STATE_ERROR;
                return WM_ERRCODE_FAILED;
            }
        }

        if (ds_info->readIndex != ds_info->send_index) {
            ds_info->ds[ds_info->readIndex].aidHeader |= 1;
            MI_CpuCopy16(&ds_info->ds[ds_info->readIndex], receive_data, sizeof(WMDataSet));
            did = 1;
            outcome = WM_ERRCODE_SUCCESS;
            ds_info->currentSeqNum = ds_info->seqNum[ds_info->readIndex];
            ds_info->readIndex = (u16)((ds_info->readIndex + 1) % WM_DS_DATASET_NUM);

            if (ds_info->doubleMode == 0 && child_mask != 0
                && ds_info->ds[ds_info->writeIndex].aidHeader == 1)
                fp = did;
            else
                fp = 0;
        }

        wm_ds_send_data_set(ds_info, 0);
        if (did != 0) {
            wm_ds_receive_data(ds_info, 0, send_data);
            if (ds_info->doubleMode == 0)
                wm_ds_send_data_set(ds_info, fp);
        }
    } else {
        int changed;

        changed = 0;
        if (state == WM_DS_STATE_RETRY_SEND) {
            ds_info->state = WM_DS_STATE_START;
            changed = 1;
        } else {
            if (ds_info->readIndex != ds_info->writeIndex) {
                if ((ds_info->ds[ds_info->readIndex].aidHeader & 1) == 0) {
                    ds_info->ds[ds_info->readIndex].aidHeader |= 1;
                } else {
                    MI_CpuCopy16(&ds_info->ds[ds_info->readIndex], receive_data, sizeof(WMDataSet));
                    changed = 1;
                    outcome = WM_ERRCODE_SUCCESS;
                    ds_info->currentSeqNum = ds_info->seqNum[ds_info->readIndex];
                    ds_info->readIndex = (u16)((ds_info->readIndex + 1) % WM_DS_DATASET_NUM);
                }
            }
        }

        if (changed != 0) {
            u16* addr = &ds_info->ds[ds_info->send_index].data[WM_DS_CHILD_DATA_HALFWORDS];
            WMErrCode cr;
            MI_CpuCopy16(send_data, addr, ds_info->dataLength);
            cr = WM_SetMPDataToPort(
                    wm_ds_set_data_callback,
                    addr,
                    ds_info->dataLength,
                    ds_info->aidBitmap,
                    ds_info->port,
                    WM_PRIORITY_HIGH
            );
            ds_info->send_index = (u16)((ds_info->send_index + 1) % WM_DS_DATASET_NUM);
            if (cr != WM_ERRCODE_OPERATING && cr != WM_ERRCODE_SUCCESS) {
                ds_info->state = WM_DS_STATE_ERROR;
                outcome = WM_ERRCODE_FAILED;
            }
        }
    }

    return outcome;
}

void wm_ds_set_data_callback(void* arg)
{
    WMPortSendCallback* handler = (WMPortSendCallback*)arg;
    WMArm9Buf* c = WM_GetSystemWork();
    WMDataSharingInfo* ds_info = (WMDataSharingInfo*)c->portCallbackArgument[handler->port];
    DC_InvalidateRange(&c->status->aid, sizeof(u16));
    u16 v = c->status->aid;
    int kind = handler->errcode;
    if (kind == WM_ERRCODE_SUCCESS) {
        if (v != 0)
            return;
        ds_info->seqNum[ds_info->send_index] = (u16)(handler->seqNo >> 1);
        ds_info->send_index = (u16)((ds_info->send_index + 1) % WM_DS_DATASET_NUM);
    } else if (kind == WM_ERRCODE_SEND_QUEUE_FULL) {
        if (v != 0) {
            ds_info->send_index = (u16)((ds_info->send_index + WM_DS_DATASET_NUM - 1) % WM_DS_DATASET_NUM);
        }
        ds_info->state = WM_DS_STATE_RETRY_SEND;
    } else {
        ds_info->state = WM_DS_STATE_ERROR;
    }
}

void wm_ds_parent_recv_callback(void* arg)
{
    WMPortRecvCallback* handler = (WMPortRecvCallback*)arg;
    WMDataSharingInfo* ds_info = (WMDataSharingInfo*)handler->arg;
    if (handler->errcode == WM_ERRCODE_SUCCESS) {
        switch (handler->state) {
            case WM_STATECODE_PORT_RECV:
                wm_ds_receive_data(ds_info, handler->aid, handler->data);
                wm_ds_send_data_set(ds_info, 0);
                return;
            case WM_STATECODE_CONNECTED:
                wm_ds_send_data_set(ds_info, 0);
                return;
            case WM_STATECODE_DISCONNECTED: {
                u16 mask = (u16)(1 << handler->aid);
                OSIntrMode saved = OS_DisableInterrupts();
                u16 write_index = ds_info->writeIndex;
                ds_info->ds[write_index].aidHeader &= ~mask;
                if (ds_info->doubleMode == 1) {
                    int n = (ds_info->writeIndex + 1) % WM_DS_DATASET_NUM;
                    ds_info->ds[n].aidHeader &= ~mask;
                }
                OS_RestoreInterrupts(saved);
                wm_ds_send_data_set(ds_info, 0);
                if (ds_info->doubleMode == 1)
                    wm_ds_send_data_set(ds_info, 0);
                return;
            }
            default:
                return;
        }
    }
    ds_info->state = WM_DS_STATE_ERROR;
}

void wm_ds_child_recv_callback(void* arg)
{
    WMPortRecvCallback* handler = (WMPortRecvCallback*)arg;
    WMArm9Buf* h = WM_GetSystemWork();
    WMDataSharingInfo* ds_info = (WMDataSharingInfo*)handler->arg;
    if (handler->errcode == WM_ERRCODE_SUCCESS) {
        u32 length;
        u16* source;
        {
            u16 v = handler->state;
            if (v == WM_STATECODE_CONNECTED)
                return;
            if (v == WM_STATECODE_DISCONNECTED)
                return;
            if (v != WM_STATECODE_PORT_RECV)
                return;
        }
        length = handler->length;
        if (length != ds_info->dataSetLength) {
            if (length > sizeof(WMDataSet))
                length = sizeof(WMDataSet);
        }
        DC_InvalidateRange(&h->status->aid, sizeof(u16));
        if (length < WM_DS_HEADER_SIZE)
            return;
        source = handler->data;
        if (*source == 0)
            return;
        if ((1u << h->status->aid) == 0)
            return;
        MI_CpuCopy16(source, &ds_info->ds[ds_info->writeIndex], length);
        ds_info->seqNum[ds_info->writeIndex] = handler->seqNo >> 1;
        ds_info->writeIndex = (ds_info->writeIndex + 1) % WM_DS_DATASET_NUM;
    } else {
        ds_info->state = WM_DS_STATE_ERROR;
    }
}

void wm_ds_receive_data(WMDataSharingInfo* ds_info, int aid, const void* data)
{
    u16 mask = (u16)(1 << aid);
    u16 aidBitmap = ds_info->aidBitmap;
    u16 idx;
    volatile u16 zero;
    u16* slot;
    OSIntrMode s;

    if ((aidBitmap & mask) == 0)
        return;

    idx = ds_info->writeIndex;
    if ((mask & ds_info->ds[idx].aidHeader) == 0) {
        if (ds_info->doubleMode != 1)
            return;
        idx = (idx + 1) % WM_DS_DATASET_NUM;
        if ((mask & ds_info->ds[idx].aidHeader) == 0)
            return;
    }

    slot = wm_get_shared_data_address(ds_info, aidBitmap, ds_info->ds[idx].data, aid);
    if (data != 0) {
        MI_CpuCopy16(data, slot, ds_info->dataLength);
    } else {
        zero = 0;
        MI_CpuFill16(slot, zero, ds_info->dataLength);
    }
    s = OS_DisableInterrupts();
    ds_info->ds[idx].aidHeader &= ~mask;
    ds_info->ds[idx].receivedBitmap |= mask;
    OS_RestoreInterrupts(s);
}

void wm_ds_send_data_set(WMDataSharingInfo* ds_info, int exclude_parent)
{
    WMArm9Buf* ctx;
    OSIntrMode saved;
    u16 slot;
    u16 next;
    u16 mask;
    u16 prev_slot;
    u16 new_slot;
    volatile u16 zero;
    WMErrCode ret;

    ctx = WM_GetSystemWork();
    saved = OS_DisableInterrupts();
    slot = ds_info->writeIndex;
    if (ds_info->ds[slot].aidHeader == 0) {
        DC_InvalidateRange(&ctx->status->mp_readyBitmap, sizeof(u16));

        prev_slot = ds_info->writeIndex;
        next = (u16)((prev_slot + 1) % WM_DS_DATASET_NUM);
        mask = ctx->status->mp_readyBitmap;
        new_slot = (ds_info->doubleMode == 1) ? (u16)((next + 1) % WM_DS_DATASET_NUM) : next;

        zero = 0;
        MI_CpuFill16(&ds_info->ds[new_slot], zero, sizeof(WMDataSet));

        ds_info->ds[new_slot].aidHeader = (u16)(ds_info->aidBitmap & (mask | 1));
        ds_info->writeIndex = next;
        ds_info->ds[prev_slot].aidHeader = ds_info->aidBitmap;
        if (exclude_parent == 1) {
            ds_info->ds[prev_slot].aidHeader &= ~1;
        }

        OS_RestoreInterrupts(saved);

        ret = WM_SetMPDataToPort(
                wm_ds_set_data_callback,
                &ds_info->ds[prev_slot].aidHeader,
                ds_info->dataSetLength,
                (u16)(ds_info->aidBitmap & mask),
                ds_info->port,
                WM_PRIORITY_HIGH
        );

        if (ret == WM_ERRCODE_NO_CHILD) {
            ds_info->seqNum[prev_slot] = WM_DS_SEQ_NONE;
            ds_info->send_index = (u16)((ds_info->send_index + 1) % WM_DS_DATASET_NUM);
        } else if (ret != WM_ERRCODE_SUCCESS && ret != WM_ERRCODE_OPERATING) {
            ds_info->state = WM_DS_STATE_ERROR;
        }
    } else {
        OS_RestoreInterrupts(saved);
    }
}

u16* WM_GetSharedDataAddress(WMDataSharingInfo* ds_info, WMDataSet* receive_data, int aid)
{
    if (ds_info == 0)
        return 0;
    if (receive_data == 0)
        return 0;
    if ((receive_data->receivedBitmap & (1u << aid)) == 0)
        return 0;
    return wm_get_shared_data_address(ds_info, receive_data->aidHeader, receive_data->data, aid);
}

u16* wm_get_shared_data_address(WMDataSharingInfo* ds_info, unsigned aidBitmap, u16* receive_buf, int aid)
{
    int i;
    u16 bit = 1;
    for (i = 0; i < aid; i++) {
        if (aidBitmap & bit)
            receive_buf = (u16*)((u8*)receive_buf + ds_info->dataLength);
        bit <<= 1;
    }
    return receive_buf;
}
