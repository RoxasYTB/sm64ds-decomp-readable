#ifndef NITRO_WBT_H
#define NITRO_WBT_H

#include "base_types.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef void (*WBTCallback)(void *);

typedef enum WBTCommandType {
    WBT_CMD_REQ_NONE,
    WBT_CMD_REQ_WAIT,
    WBT_CMD_REQ_SYNC,
    WBT_CMD_RES_SYNC,
    WBT_CMD_REQ_GET_BLOCK,
    WBT_CMD_RES_GET_BLOCK,
    WBT_CMD_REQ_GET_BLOCKINFO,
    WBT_CMD_RES_GET_BLOCKINFO,
    WBT_CMD_REQ_GET_BLOCK_DONE,
    WBT_CMD_RES_GET_BLOCK_DONE,
    WBT_CMD_REQ_USER_DATA,
    WBT_CMD_RES_USER_DATA,
    WBT_CMD_SYSTEM_CALLBACK,
    WBT_CMD_PREPARE_SEND_DATA,
    WBT_CMD_REQ_ERROR,
    WBT_CMD_RES_ERROR,
    WBT_CMD_CANCEL
} WBTCommandType;

#define WBT_USER_ID_LEN 32
#define WBT_SIZE_USER_DATA 9

#define WBT_BLOCK_LIST_TYPE_COMMON 0
#define WBT_BLOCK_LIST_TYPE_USER 1

typedef struct WBTBlockInfo {
    u32 id;
    s32 block_size;
    u8 user_id[WBT_USER_ID_LEN];
} WBTBlockInfo;

typedef struct WBTBlockInfoList {
    WBTBlockInfo data_info;
    struct WBTBlockInfoList *next;
    void *data_ptr;
    u16 permission_bmp;
    u16 block_type;
} WBTBlockInfoList;

typedef struct WBTRequestSyncCallback {
    s16 num_of_list;
    s16 peer_packet_size;
    s16 my_packet_size;
    u16 pad1;
    u32 padd2[2];
} WBTRequestSyncCallback;

typedef struct WBTGetBlockDoneCallback {
    u32 block_id;
} WBTGetBlockDoneCallback;

typedef struct WBTPrepareSendDataCallback {
    u32 block_id;
    s32 block_seq_no;
    void *data_ptr;
    s16 own_packet_size;
    u16 padd;
} WBTPrepareSendDataCallback;

typedef struct WBTRecvUserDataCallback {
    u8 data[WBT_SIZE_USER_DATA];
    u8 size;
    u8 padd[3];
} WBTRecvUserDataCallback;

typedef struct WBTGetBlockCallback {
    u32 block_id;
    u32 recv_data_size;
    u8 *recv_buf_table[16];
    u32 *pkt_bmp_table[16];
} WBTGetBlockCallback;

typedef struct WBTCommand {
    WBTCommandType command;
    WBTCommandType event;
    u16 target_bmp;
    u16 peer_bmp;
    u8 my_cmd_counter;
    u8 peer_cmd_counter;
    s16 result;
    WBTCallback callback;
    union {
        WBTRequestSyncCallback sync;
        WBTGetBlockDoneCallback blockdone;
        WBTPrepareSendDataCallback prepare_send_data;
        WBTRecvUserDataCallback user_data;
        WBTGetBlockCallback get;
    } u;
} WBTCommand;

void WBT_InitParent(int, int, WBTCallback);
void WBT_InitChild(WBTCallback);
void WBT_End(void);
int WBT_AidbitmapToAid(u16);
int WBT_GetOwnAid(void);
void WBT_SetOwnAid(int);
int WBT_CalcPacketbitmapSize(int);
int WBT_NumOfRegisteredBlock(void);
int WBT_RegisterBlock(WBTBlockInfoList *, u32, const void *, const void *, int, u16);
WBTBlockInfoList *WBT_UnregisterBlock(u32);
int WBT_SetPacketSize(int, int);
int WBT_MpParentSendHook(void *, int);
int WBT_MpChildSendHook(void *, int);

void WBT_RequestSync(u16, WBTCallback);
void WBT_GetBlockInfo(u16, int, const void *, WBTCallback);
void WBT_GetBlock(u16, u32, const void *, u32, const void *, WBTCallback);
int WBT_PutUserData(u16, const void *, int, WBTCallback);

#ifdef __cplusplus
}
#endif

#endif
