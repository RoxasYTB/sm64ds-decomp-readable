#ifndef PRIVATE_WM_VIEWS_H
#define PRIVATE_WM_VIEWS_H

#include "nitro/wm/wm_work_area.h"

typedef struct WMArm9Buf {
    void *WM7;
    WMStatus *status;
    char pad_08[0xc - 0x8];
    void *fifo9to7;
    void *fifo7to9;
    WMCallbackFunc callbackTable[WM_NUM_OF_CALLBACK];
    WMCallbackFunc indCallback;
    WMCallbackFunc portCallbackTable[WM_NUM_OF_PORT];
    void *portCallbackArgument[WM_NUM_OF_PORT];
    char pad_12c[0x13c - 0x12c];
    int initCleared;
    char pad_140[0x560 - 0x140];
    unsigned short dmaNo;
} WMArm9Buf;

typedef struct WmStartParentCallback {
    unsigned short apiid;
    unsigned short errcode;
    unsigned short wlCmdID;
    unsigned short wlResult;
    unsigned short state;
    unsigned char macAddress[6];
    unsigned short aid;
} WmStartParentCallback;

typedef struct WMPortRecvCallback {
    unsigned short apiid;
    unsigned short errcode;
    unsigned short state;
    unsigned short port;
    void *recvBuf;
    unsigned short *data;
    unsigned short length;
    unsigned short aid;
    unsigned char macAddress[6];
    unsigned short seqNo;
    void *arg;
    unsigned short myAid;
    unsigned short connectedAidBitmap;
    unsigned char ssid[24];
    unsigned short reason;
    unsigned short rsv;
    unsigned short maxSendDataSize;
    unsigned short maxRecvDataSize;
} WMPortRecvCallback;

typedef struct WMDataSet {
    unsigned short aidHeader;
    unsigned short receivedBitmap;
    unsigned short data[WM_DS_DATA_SIZE / sizeof(unsigned short)];
} WMDataSet;

typedef char WMDataSet_size_must_be_0x100[sizeof(WMDataSet) == 0x100 ? 1 : -1];

typedef struct WMDataSharingInfo {
    WMDataSet ds[WM_DS_DATASET_NUM];
    unsigned short seqNum[WM_DS_DATASET_NUM];
    unsigned short writeIndex;
    unsigned short sendIndex;
    unsigned short readIndex;
    unsigned short aidBitmap;
    unsigned short dataLength;
    unsigned short stationNumber;
    unsigned short dataSetLength;
    unsigned short port;
    unsigned short doubleMode;
    unsigned short currentSeqNum;
    unsigned short state;
    unsigned short reserved[1];
} WMDataSharingInfo;

typedef char WMDataSharingInfo_size_must_be_0x420[sizeof(WMDataSharingInfo) == 0x420 ? 1 : -1];

#ifdef __cplusplus
extern "C" {
#endif
WMArm9Buf *WM_GetSystemWork(void);
WMErrCode WM_CheckStateEx(int paramNum, ...);
WMErrCode WM_SendCommand(WMApiid id, unsigned short paramNum, ...);
void WM_SetCallbackTable(WMApiid id, WMCallbackFunc callback);
WMErrCode WMi_CheckIdle(void);
WMErrCode WMi_CheckInitialized(void);

WMErrCode WM_StartDataSharing(WMDataSharingInfo *, unsigned short, int, int, int);
WMErrCode WM_StepDataSharing(WMDataSharingInfo *, const void *, WMDataSet *);
unsigned short *WM_GetSharedDataAddress(WMDataSharingInfo *, WMDataSet *, int);
#ifdef __cplusplus
}
#endif

#endif
