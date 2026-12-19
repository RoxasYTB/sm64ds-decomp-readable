#ifndef WMWORK_H
#define WMWORK_H

#include "nitro/wm/wm_types.h"

typedef struct {
    unsigned short apiid;
    unsigned short errcode;
    unsigned short wlCmdID;
    unsigned short wlResult;
    unsigned short state;
    unsigned short macAddress[3];
    unsigned short channel;
    unsigned short linkLevel;
    unsigned short ssidLength;
    unsigned short ssid[16];
    unsigned short gameInfoLength;
    unsigned short gameInfo[0x40];
} WmStartScanCallback;

typedef struct {
    WMBssDesc bssDesc;
    WmStartScanCallback scan;
    unsigned char pad_178[8];
} WmParentRecord;

typedef struct WmStartConnectCallback {
    unsigned short apiid;
    unsigned short errcode;
    unsigned short wlCmdID;
    unsigned short wlResult;
    unsigned short state;
    unsigned short aid;
} WmStartConnectCallback;

typedef struct {
    unsigned char wmSysBuf[0x1300];
    WMParentParam parentParam;
    WMBssDesc scanBuf;
    unsigned short parentMaxSize;
    unsigned short childMaxSize;
    char *sendBuf;
    char *recvBuf;
    void (*stateCallback)(void *);
    unsigned char mpSending;
    unsigned char initialized;
    unsigned char pad_1412[6];
    WMStatus status;
    unsigned char pad_1d48[0xd0];
    unsigned short sendBufSize;
    unsigned short recvBufSize;
    void (*userCallback)(int, void *);
    struct WMBssDesc *connectBssDesc;
    unsigned short mode;
    unsigned short resetting;
    unsigned short mpStarted;
    unsigned short childBitmap;
    unsigned short mpContinuous;
    unsigned char pad_1e2e[2];
    unsigned char uname[8];
    unsigned char gname[16];
    unsigned char pad_1e48[0x98];
    unsigned short parentCount;
    unsigned short aid;
    int scanContinue;
    int scanNextChannel;
    int lastParentIndex;
    unsigned char pad_1ef0[0x10];
    WmParentRecord parents[16];
} WmWork;

typedef char WmStartScanCallback_size_must_be_0xb8[sizeof(WmStartScanCallback) == 0xb8 ? 1 : -1];
typedef char WmParentRecord_size_must_be_0x180[sizeof(WmParentRecord) == 0x180 ? 1 : -1];
typedef char WmWork_size_must_be_0x3700[sizeof(WmWork) == 0x3700 ? 1 : -1];

#endif
