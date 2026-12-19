#ifndef NITRO_WM_WM_H
#define NITRO_WM_WM_H

#ifdef __cplusplus
extern "C" {
#endif

typedef enum WMApiid {
    WM_APIID_INITIALIZE = 0,
    WM_APIID_RESET,
    WM_APIID_END,
    WM_APIID_ENABLE,
    WM_APIID_DISABLE,
    WM_APIID_POWER_ON,
    WM_APIID_POWER_OFF,
    WM_APIID_SET_P_PARAM,
    WM_APIID_START_PARENT,
    WM_APIID_END_PARENT,
    WM_APIID_START_SCAN,
    WM_APIID_END_SCAN,
    WM_APIID_START_CONNECT,
    WM_APIID_DISCONNECT,
    WM_APIID_START_MP,
    WM_APIID_SET_MP_DATA,
    WM_APIID_END_MP,
    WM_APIID_START_DCF,
    WM_APIID_SET_DCF_DATA,
    WM_APIID_END_DCF,
    WM_APIID_SET_WEPKEY,
    WM_APIID_START_KS,
    WM_APIID_END_KS,
    WM_APIID_GET_KEYSET,
    WM_APIID_SET_GAMEINFO,
    WM_APIID_SET_BEACON_IND,
    WM_APIID_START_TESTMODE,
    WM_APIID_STOP_TESTMODE,
    WM_APIID_VALARM_MP,
    WM_APIID_SET_LIFETIME,
    WM_APIID_MEASURE_CHANNEL,
    WM_APIID_INDICATION = 0x80,
    WM_APIID_PORT_SEND,
    WM_APIID_PORT_RECV,
    WM_APIID_READ_STATUS
} WMApiid;

typedef enum WMErrCode {
    WM_ERRCODE_SUCCESS = 0,
    WM_ERRCODE_FAILED = 1,
    WM_ERRCODE_OPERATING = 2,
    WM_ERRCODE_ILLEGAL_STATE = 3,
    WM_ERRCODE_WM_DISABLE = 4,
    WM_ERRCODE_NO_KEYSET = 5,
    WM_ERRCODE_NO_DATASET = 5,
    WM_ERRCODE_INVALID_PARAM = 6,
    WM_ERRCODE_NO_CHILD = 7,
    WM_ERRCODE_FIFO_ERROR = 8,
    WM_ERRCODE_TIMEOUT = 9,
    WM_ERRCODE_SEND_QUEUE_FULL = 10,
    WM_ERRCODE_NO_ENTRY = 11,
    WM_ERRCODE_OVER_MAX_ENTRY = 12,
    WM_ERRCODE_INVALID_POLLBITMAP = 13,
    WM_ERRCODE_NO_DATA = 14,
    WM_ERRCODE_SEND_FAILED = 15,
    WM_ERRCODE_DCF_TEST,
    WM_ERRCODE_WL_INVALID_PARAM,
    WM_ERRCODE_WL_LENGTH_ERR,
    WM_ERRCODE_FLASH_ERROR
} WMErrCode;

typedef enum WMState {
    WM_STATE_READY = 0,
    WM_STATE_STOP,
    WM_STATE_IDLE,
    WM_STATE_CLASS1,
    WM_STATE_TESTMODE,
    WM_STATE_SCAN,
    WM_STATE_CONNECT,
    WM_STATE_PARENT,
    WM_STATE_CHILD,
    WM_STATE_MP_PARENT,
    WM_STATE_MP_CHILD,
    WM_STATE_DCF_CHILD
} WMState;

typedef enum WMStateCode {
    WM_STATECODE_PARENT_START = 0,
    WM_STATECODE_BEACON_SENT = 2,
    WM_STATECODE_SCAN_START = 3,
    WM_STATECODE_PARENT_NOT_FOUND = 4,
    WM_STATECODE_PARENT_FOUND = 5,
    WM_STATECODE_CONNECT_START = 6,
    WM_STATECODE_BEACON_LOST = 8,
    WM_STATECODE_CONNECTED = 7,
    WM_STATECODE_CHILD_CONNECTED = 7,
    WM_STATECODE_DISCONNECTED = 9,
    WM_STATECODE_DISCONNECTED_FROM_MYSELF = 26,
    WM_STATECODE_MP_START = 10,
    WM_STATECODE_MPEND_IND = 11,
    WM_STATECODE_MP_IND = 12,
    WM_STATECODE_MPACK_IND = 13,
    WM_STATECODE_DCF_START = 14,
    WM_STATECODE_DCF_IND = 15,
    WM_STATECODE_BEACON_RECV = 16,
    WM_STATECODE_DISASSOCIATE = 17,
    WM_STATECODE_REASSOCIATE = 18,
    WM_STATECODE_AUTHENTICATE = 19,
    WM_STATECODE_PORT_INIT = 25,
    WM_STATECODE_PORT_SEND = 20,
    WM_STATECODE_PORT_RECV = 21,
    WM_STATECODE_FIFO_ERROR = 22,
    WM_STATECODE_INFORMATION = 23,
    WM_STATECODE_UNKNOWN = 24
} WMStateCode;

typedef enum WMLinkLevel {
    WM_LINK_LEVEL_0 = 0,
    WM_LINK_LEVEL_1,
    WM_LINK_LEVEL_2,
    WM_LINK_LEVEL_3,
    WM_LINK_LEVEL_MAX
} WMLinkLevel;

typedef enum WMDataSharingState {
    WM_DS_STATE_READY = 0,
    WM_DS_STATE_START,
    WM_DS_STATE_RETRY_SEND,
    WM_DS_STATE_ERROR
} WMDataSharingState;

#define WM_NUM_OF_CALLBACK 0x25
#define WM_NUM_OF_PORT 16

#define WM_DS_HEADER_SIZE 4
#define WM_DS_DATA_SIZE 252
#define WM_DS_DATASET_NUM 4

#define WM_ATTR_FLAG_ENTRY 0x0001
#define WM_ATTR_FLAG_MB 0x0002
#define WM_ATTR_FLAG_KS 0x0004
#define WM_ATTR_FLAG_CS 0x0008

typedef enum WMPriority {
    WM_PRIORITY_URGENT = 0,
    WM_PRIORITY_HIGH,
    WM_PRIORITY_NORMAL,
    WM_PRIORITY_LOW
} WMPriority;

typedef void (*WMCallbackFunc)(void *);

typedef struct WMCallback {
    unsigned short apiid;
    unsigned short errcode;
    unsigned short wlCmdID;
    unsigned short wlResult;
} WMCallback;

typedef struct WMBssDesc {
    unsigned char pad_00[0xc];
    unsigned short ssid[0x10];
    unsigned char pad_2c[0xa];
    unsigned short channel;
    unsigned char pad_38[4];
    unsigned short gameInfoLength;
    unsigned char pad_3e[6];
    struct {
        unsigned short ggid[2];
        unsigned short tgid;
        unsigned char userGameInfoLength;
        unsigned char attribute;
        unsigned short parentMaxSize;
        unsigned short childMaxSize;
    } gameInfo;
    unsigned char pad_50[0xc0 - 0x50];
} WMBssDesc;

typedef char WMBssDesc_size_must_be_0xc0[sizeof(WMBssDesc) == 0xc0 ? 1 : -1];

typedef struct WMParentParam {
    unsigned short *userGameInfo;
    unsigned short userGameInfoLength;
    unsigned short ggid[2];
    unsigned short tgid;
    unsigned short entryFlag;
    unsigned short maxEntry;
    unsigned short multiBootFlag;
    unsigned short KS_Flag;
    unsigned short CS_Flag;
    unsigned short beaconPeriod;
    unsigned short rsv[12];
    unsigned short channel;
    unsigned short parentMaxSize;
    unsigned short childMaxSize;
    unsigned short rsv2[5];
} WMParentParam;

typedef char WMParentParam_size_must_be_0x40[sizeof(WMParentParam) == 0x40 ? 1 : -1];

typedef struct WMScanParam {
    WMBssDesc *scanBuf;
    unsigned short channel;
    unsigned short maxChannelTime;
    unsigned short bssid[3];
    unsigned char pad_0e[0x20 - 0xe];
} WMScanParam;

typedef char WMScanParam_size_must_be_0x20[sizeof(WMScanParam) == 0x20 ? 1 : -1];

typedef struct WMMpRecvBuf {
    unsigned short rsv1[3];
    unsigned short length;
    unsigned short rsv2[1];
    unsigned short ackTimeStamp;
    unsigned short timeStamp;
    unsigned short rate_rssi;
    unsigned short rsv3[2];
    unsigned short rsv4[2];
    unsigned char destAdrs[6];
    unsigned char srcAdrs[6];
    unsigned short rsv5[3];
    unsigned short seqCtrl;
    unsigned short txop;
    unsigned short bitmap;
    unsigned short wmHeader;
    unsigned short data[2];
} WMMpRecvBuf;

typedef struct WMMpRecvData {
    unsigned short length;
    unsigned short rate_rssi;
    unsigned short aid;
    unsigned short noResponse;
    unsigned short wmHeader;
    unsigned short cdata[1];
} WMMpRecvData;

typedef struct WMMpRecvHeader {
    unsigned short bitmap;
    unsigned short errBitmap;
    unsigned short count;
    unsigned short length;
    unsigned short txCount;
    WMMpRecvData data[1];
} WMMpRecvHeader;

typedef char WMMpRecvBuf_size_must_be_0x36[sizeof(WMMpRecvBuf) == 0x36 ? 1 : -1];
typedef char WMMpRecvData_size_must_be_0xc[sizeof(WMMpRecvData) == 0xc ? 1 : -1];
typedef char WMMpRecvHeader_size_must_be_0x16[sizeof(WMMpRecvHeader) == 0x16 ? 1 : -1];

typedef struct WMStartMPCallback {
    unsigned short apiid;
    unsigned short errcode;
    unsigned short state;
    unsigned char reserved[2];
    WMMpRecvBuf *recvBuf;
    unsigned short timeStamp;
    unsigned short rate_rssi;
    unsigned char destAdrs[6];
    unsigned char srcAdrs[6];
    unsigned short seqNum;
    unsigned short tmptt;
    unsigned short pollbmp;
    unsigned short reserved2;
} WMStartMPCallback;

typedef struct WMMeasureChannelCallback {
    unsigned short apiid;
    unsigned short errcode;
    unsigned short wlCmdID;
    unsigned short wlResult;
    unsigned short channel;
    unsigned short ccaBusyRatio;
#ifdef __cplusplus
    void OnChannelMeasured();
#endif
} WMMeasureChannelCallback;

typedef struct WMIndCallback {
    unsigned short apiid;
    unsigned short errcode;
    unsigned short state;
    unsigned short reason;
} WMIndCallback;

typedef struct WMStatus {
    unsigned short state;
    char pad_002[0x10 - 0x2];
    int mp_flag;
    char pad_014[0x46 - 0x14];
    unsigned short mp_recvBufSize;
    char pad_048[0x86 - 0x48];
    unsigned short mp_readyBitmap;
    char pad_088[0xb8 - 0x88];
    unsigned short linkLevel;
    char pad_0ba[0xe4 - 0xba];
    WMParentParam pparam;
    char pad_124[0x17e - 0x124];
    unsigned short child_bitmap;
    char pad_180[0x184 - 0x180];
    unsigned short aid;
    char pad_186[0x18e - 0x186];
    unsigned short mp_maxSendSize;
    unsigned short mp_maxRecvSize;
    char pad_192[0x1f2 - 0x192];
    unsigned short allowedChannel;
    char pad_1f4[0x930 - 0x1f4];
} WMStatus;

typedef char WMStatus_size_must_be_0x930[sizeof(WMStatus) == 0x930 ? 1 : -1];

#ifdef __cplusplus
}
#endif

#endif
