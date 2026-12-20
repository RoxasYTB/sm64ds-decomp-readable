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
} WmScanStartedArg;

typedef struct {
    WMBssDesc bssDesc;
    WmScanStartedArg scan;
    unsigned char pad_178[8];
} WmParentEntry;

typedef struct WmConnectStartedArg {
    unsigned short apiid;
    unsigned short errcode;
    unsigned short wlCmdID;
    unsigned short wlResult;
    unsigned short state;
    unsigned short aid;
} WmConnectStartedArg;

typedef struct {
    unsigned char wmSysBuf[0x1300];
    WMParentParam parentParam;
    WMBssDesc scan_buf;
    unsigned short parentMaxSize;
    unsigned short childMaxSize;
    char* sendBuf;
    char* recv_buf;
    void (*stateCallback)(void*);
    unsigned char mpSending;
    unsigned char initialized;
    unsigned char pad_1412[6];
    WMStatus status;
    unsigned char pad_1d48[0xd0];
    unsigned short sendBufSize;
    unsigned short recvBufSize;
    void (*userCallback)(int, void*);
    struct WMBssDesc* connectBssDesc;
    unsigned short mode;
    unsigned short resetting;
    unsigned short mpStarted;
    unsigned short childBitmap;
    unsigned short mpContinuous;
    unsigned char pad_1e2e[2];
    unsigned char uname[8];
    unsigned char gname[16];
    unsigned short mpBusy;
    unsigned char pad_1e4a[0x96];
    unsigned short parentCount;
    unsigned short aid;
    int scanContinue;
    int scanNextChannel;
    int lastParentIndex;
    unsigned char pad_1ef0[0x10];
    WmParentEntry parents[16];
} WmContext;

typedef char WmScanStartedArgSizeMustBe0xb8[sizeof(WmScanStartedArg) == 0xb8 ? 1 : -1];
typedef char WmParentEntrySizeMustBe0x180[sizeof(WmParentEntry) == 0x180 ? 1 : -1];
typedef char WmContextSizeMustBe0x3700[sizeof(WmContext) == 0x3700 ? 1 : -1];

#endif
