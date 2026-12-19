#ifndef ARM9_WBT_H
#define ARM9_WBT_H

#include "nitro/wbt/wbt_interface.h"

typedef struct WBTPacketBitmap {
    int length;
    int count;
    int next;

    int current;
    int recv_count;
    unsigned int *bitmap;
    unsigned char *buffer;
} WBTPacketBitmap;

typedef struct WBTPeerRecv {
    WBTPacketBitmap pkt_bmp;
    unsigned int blockinfo_bits[10];
} WBTPeerRecv;

typedef struct WBTPeerRecord {
    unsigned char state;
    unsigned char command;
    unsigned char cmd_counter;
    unsigned char last_cmd_counter;
    short my_packet_size;
    short peer_packet_size;
    unsigned short target_bmp;
    short num_of_list;
    unsigned char pad_0c;
    unsigned char user_data_size;
    unsigned char pad_0e[2];
    int block_id;
    int seq_no;
    unsigned char pad_18[8];
    const unsigned char *user_data;
    WBTPeerRecv recv;
} WBTPeerRecord;

typedef struct WBTWork {
    WBTCommand cmd;
    WBTCommand queued_cmd;
    WBTCommand system_cmd;
    WBTPeerRecord peer[16];
} WBTWork;

#ifdef __cplusplus
extern "C" {
#endif
int WBTi_MakeParentSendPacket(void *, int);
int WBTi_MakeChildSendPacket(void *, int);
int WBTi_TryResUserData(WBTWork *, int, void *, int);
int WBTi_TryResSync(WBTWork *, int, void *, int);
int WBTi_TryResGetBlockInfo(WBTWork *, int, void *, int);
int WBTi_TryResGetBlockDone(WBTWork *, int, void *, int);
int WBTi_TryResGetBlock(WBTWork *, int, void *, int);
int WBTi_ContinueCommand(WBTWork *, void *, int);
int WBTi_StartQueuedCommand(WBTWork *, void *, int);
#ifdef __cplusplus
}
#endif

typedef char WBTCommand_size_must_be_0x9c[sizeof(WBTCommand) == 0x9c ? 1 : -1];
typedef char WBTBlockInfoList_size_must_be_0x34[sizeof(WBTBlockInfoList) == 0x34 ? 1 : -1];
typedef char WBTPeerRecord_size_must_be_0x68[sizeof(WBTPeerRecord) == 0x68 ? 1 : -1];
typedef char WBTWork_peer_must_be_at_0x1d4[(int)&((WBTWork *)0)->peer == 0x1d4 ? 1 : -1];

#define WBT_MAX_PEERS           16
#define WBT_TARGET_BMP_PEERS    0xfffe
#define WBT_TARGET_BMP_ALL      0xffff
#define WBT_BITMAP_BIT_MASK     0x1f
#define WBT_PACKET_OVERHEAD     0xe
#define WBT_COMMAND_SIZE        0x9c

#endif
