/* NitroSDK wbt_context.c: the wireless-block-transfer protocol state machine,
 * packet bitmaps and packet writers. The library has two translation units;
 * this is the internal context half, with the public API in wbt_api.c. */
#include "types.h"
#include "nitro/mi/memory.h"
#include "private/arm9_wbt.h"
#include "nitro/wbt.h"


/* The receive parser's fields (WBTi_ParsePacket): the byte or word it reads next */
#define WBT_FIELD_COMMAND        1
#define WBT_FIELD_TARGET_BMP     2
#define WBT_FIELD_COUNTER        3
#define WBT_FIELD_NUM_OF_LIST    4
#define WBT_FIELD_PACKET_SIZES   5
#define WBT_FIELD_BLOCK_ID       7
#define WBT_FIELD_SEQ_NO         8
#define WBT_FIELD_USER_DATA      9
#define WBT_FIELD_USER_DATA_SIZE 10
#define WBT_BLOCK_ID_LIST_LIMIT  1000 /* ids below it index the block list; from it up they name a registered block */
#define WBT_BITMAP_BIT_MASK      0x1f /* the bit of a 32-bit bitmap word; the index >> 5 picks the word */
#define WBT_PEER_STATE_COMPLETE 2 /* the peer's packet is parsed (1: still parsing) */
#define WBT_MAX_PEERS           16 /* one record per aid */
/* the result WBTi_ParsePacket reports with a RES_ERROR callback */
#define WBT_RESULT_BAD_COMMAND  3 /* the peer's command does not fit the field being read */
#define WBT_RESULT_BAD_FIELD    4 /* the parser reached a field it does not know */
#define WBT_RESULT_TRUNCATED    5 /* the packet ended inside a field */
#define WBT_RESULT_STORE_FAILED 6 /* WBTi_StorePacket refused the data packet */
#define WBT_SYNC_SIZES_LEN      4 /* the own and peer packet sizes, two halfwords */
#define WBT_TARGET_BMP_PEERS    0xfffe /* every aid but 0, the parent */
#define WBT_TARGET_BMP_ALL      0xffff /* every aid */

int WBTi_StartQueuedCommand(WBTWork *work, void *buf, int size);
int WBTi_ContinueCommand(WBTWork *work, void *buf, int size);
int WBTi_TryResGetBlockInfo(WBTWork *work, int idx, void *buf, int size);
int WBTi_TryResGetBlock(WBTWork *work, int idx, void *buf, int size);
int WBTi_TryResUserData(WBTWork *work, int aid, void *buf, int size);
int WBTi_TryResGetBlockDone(WBTWork *work, int idx, void *buf, int size);
int WBTi_TryResSync(WBTWork *work, int aid, void *buf, int size);
int WBTi_ParsePacket(WBTWork *work, int aid, int buf, int size);
void WBTi_NotifyCommandResponse(WBTWork *self, int r1, int r2);
void WBTi_NotifySystemCallback(WBTWork *work, int sel, int idx, s16 a3);
int WBTi_StorePacket(WBTPacketBitmap *pkt_bmp, int idx, const void *dst);
int WBTi_FindMissingPacket(WBTPacketBitmap *pkt_bmp);
void WBTi_MarkPacketReceived(WBTPacketBitmap *pkt_bmp, int value);
int WBTi_IsPacketReceived(WBTPacketBitmap *p, int i);
void WBTi_InitPacketBitmap(WBTPacketBitmap *pkt, int length, unsigned int *bitmap, unsigned char *buffer);
char *WBTi_GetPacketData(unsigned int id, int idx);
int WBTi_ChooseSendSeqNo(unsigned int key, int val);
int WBTi_WriteResUserDataPacket(unsigned char *dst, unsigned short v, unsigned char b);
int WBTi_WriteReqUserDataPacket(unsigned char *dst, unsigned short a1, unsigned char a2, const void *a3,
                  unsigned char a4);
int WBTi_WriteResGetBlockDonePacket(unsigned char *dst, unsigned short b, int c, int d);
int WBTi_WriteReqGetBlockDonePacket(unsigned char *dst, unsigned short a1, unsigned char a2, unsigned int a3);
int WBTi_WriteResGetBlockInfoPacket(u8 *dst, u16 a, u8 b, int c, int d, const void *p, int n);
int WBTi_WriteReqGetBlockInfoPacket(unsigned char *dst, unsigned short a1, unsigned char a2, unsigned int a3,
                  unsigned int a4);
int WBTi_WriteResGetBlockPacket(u8 *dst, u16 a, u8 b, int c, int d, const void *p, int n);
int WBTi_WriteReqGetBlockPacket(unsigned char *dst, unsigned short a1, unsigned char a2, unsigned int a3,
                  unsigned int a4);
int WBTi_WriteResSyncPacket(unsigned char *dst, unsigned short a1, unsigned char a2, short a3, int a4,
                  int a5);
int WBTi_WriteReqSyncPacket(unsigned char *dst, unsigned short b, unsigned char c, int d, int e);
int WBTi_WriteReqWaitPacket(void *dst, unsigned short b, char c);

/* wbt_api.c's half of the library. */
WBTBlockInfoList *WBTi_FindBlockInfo(int key);
WBTBlockInfoList *WBTi_GetBlockInfoListHead(void);
void WBTi_SetOwnPacketSize(int v);
void WBTi_SetPeerPacketSize(int v);
int WBTi_GetOwnPacketSize(void);
int WBTi_GetPeerPacketSize(void);
void WBTi_NextCommandCounter(void);
int WBTi_GetCommandCounter(void);

/* Write a REQ_WAIT: command, target bitmap, counter. The idle packet.
 * Returns the packet length. */
int WBTi_WriteReqWaitPacket(void *dst, unsigned short b, char c) {
    char *p;
    char *q;
    unsigned char one = 1;
    unsigned short s = b;
    MI_CpuCopy8(&one, dst, 1);
    p = dst + 1;
    MI_CpuCopy8(&s, p, sizeof(u16));
    q = p + sizeof(u16);
    MI_CpuCopy8(&c, q, 1);
    return q + 1 - dst;
}

/* Write a REQ_SYNC: command, targets, counter, own then peer packet size.
 * Returns the packet length. */
int WBTi_WriteReqSyncPacket(unsigned char *dst, unsigned short b, unsigned char c, int d, int e) {
    unsigned char tag = WBT_CMD_REQ_SYNC;
    short val = b;
    unsigned char *p1, *p2, *p3, *p4;
    MI_CpuCopy8(&tag, dst, 1);
    p1 = dst + 1;
    MI_CpuCopy8(&val, p1, sizeof(u16));
    p2 = p1 + sizeof(u16);
    MI_CpuCopy8(&c, p2, 1);
    p3 = p2 + 1;
    MI_CpuCopy8(&d, p3, sizeof(u16));
    p4 = p3 + sizeof(u16);
    MI_CpuCopy8(&e, p4, sizeof(u16));
    return (p4 + 2) - dst;
}

/* Write a RES_SYNC: command, targets, counter, block count, own then peer packet size.
 * Returns the packet length. */
int WBTi_WriteResSyncPacket(unsigned char *dst, unsigned short a1, unsigned char a2, short a3, int a4,
                  int a5) {
    unsigned char hdr = WBT_CMD_RES_SYNC;
    unsigned short s = a1;
    unsigned char *p1, *p2, *p3, *p4, *p5;
    MI_CpuCopy8(&hdr, dst, 1);
    p1 = dst + 1;
    MI_CpuCopy8(&s, p1, sizeof(u16));
    p2 = p1 + sizeof(u16);
    MI_CpuCopy8(&a2, p2, 1);
    p3 = p2 + 1;
    MI_CpuCopy8(&a3, p3, sizeof(u16));
    p4 = p3 + sizeof(u16);
    MI_CpuCopy8(&a4, p4, sizeof(u16));
    p5 = p4 + sizeof(u16);
    MI_CpuCopy8(&a5, p5, sizeof(u16));
    return (p5 + 2) - dst;
}

/* Write a REQ_GET_BLOCK: command, targets, counter, block id, packet number.
 * Returns the packet length. */
int WBTi_WriteReqGetBlockPacket(unsigned char *dst, unsigned short a1, unsigned char a2, unsigned int a3,
                  unsigned int a4) {
    unsigned char hdr = WBT_CMD_REQ_GET_BLOCK;
    unsigned short s = a1;
    unsigned char *p1, *p2, *p3, *p4;
    MI_CpuCopy8(&hdr, dst, 1);
    p1 = dst + 1;
    MI_CpuCopy8(&s, p1, sizeof(u16));
    p2 = p1 + sizeof(u16);
    MI_CpuCopy8(&a2, p2, 1);
    p3 = p2 + 1;
    MI_CpuCopy8(&a3, p3, sizeof(u32));
    p4 = p3 + sizeof(u32);
    MI_CpuCopy8(&a4, p4, sizeof(u32));
    return (p4 + 4) - dst;
}

/* Write a RES_GET_BLOCK: command, targets, counter, block id, packet number, n payload bytes.
 * Returns the packet length. */
int WBTi_WriteResGetBlockPacket(u8 *dst, u16 a, u8 b, int c, int d, const void *p, int n) {
    u32 len;
    u8 kind = WBT_CMD_RES_GET_BLOCK;
    u16 a16 = a;
    u8 *p1, *p2, *p3, *p4, *p5;
    MI_CpuCopy8(&kind, dst, 1);
    p1 = dst + 1;
    MI_CpuCopy8(&a16, p1, sizeof(u16));
    p2 = p1 + sizeof(u16);
    MI_CpuCopy8(&b, p2, 1);
    p3 = p2 + 1;
    MI_CpuCopy8(&c, p3, sizeof(u32));
    p4 = p3 + sizeof(u32);
    MI_CpuCopy8(&d, p4, sizeof(u32));
    p5 = p4 + sizeof(u32);
    len = n;
    MI_CpuCopy8(p, p5, len);
    return (p5 + len) - dst;
}

/* Write a REQ_GET_BLOCKINFO: command, targets, counter, list index, packet number.
 * Returns the packet length. */
int WBTi_WriteReqGetBlockInfoPacket(unsigned char *dst, unsigned short a1, unsigned char a2, unsigned int a3,
                  unsigned int a4) {
    unsigned char hdr = WBT_CMD_REQ_GET_BLOCKINFO;
    unsigned short s = a1;
    unsigned char *p1, *p2, *p3, *p4;
    MI_CpuCopy8(&hdr, dst, 1);
    p1 = dst + 1;
    MI_CpuCopy8(&s, p1, sizeof(u16));
    p2 = p1 + sizeof(u16);
    MI_CpuCopy8(&a2, p2, 1);
    p3 = p2 + 1;
    MI_CpuCopy8(&a3, p3, sizeof(u32));
    p4 = p3 + sizeof(u32);
    MI_CpuCopy8(&a4, p4, sizeof(u32));
    return (p4 + 4) - dst;
}

/* Write a RES_GET_BLOCKINFO: command, targets, counter, list index, packet number, n payload bytes.
 * Returns the packet length. */
int WBTi_WriteResGetBlockInfoPacket(u8 *dst, u16 a, u8 b, int c, int d, const void *p, int n) {
    u32 len;
    u8 kind = WBT_CMD_RES_GET_BLOCKINFO;
    u16 a16 = a;
    u8 *p1, *p2, *p3, *p4, *p5;
    MI_CpuCopy8(&kind, dst, 1);
    p1 = dst + 1;
    MI_CpuCopy8(&a16, p1, sizeof(u16));
    p2 = p1 + sizeof(u16);
    MI_CpuCopy8(&b, p2, 1);
    p3 = p2 + 1;
    MI_CpuCopy8(&c, p3, sizeof(u32));
    p4 = p3 + sizeof(u32);
    MI_CpuCopy8(&d, p4, sizeof(u32));
    p5 = p4 + sizeof(u32);
    len = n;
    MI_CpuCopy8(p, p5, len);
    return (p5 + len) - dst;
}

/* Write a REQ_GET_BLOCK_DONE: command, targets, counter, block id.
 * Returns the packet length. */
int WBTi_WriteReqGetBlockDonePacket(unsigned char *dst, unsigned short a1, unsigned char a2, unsigned int a3) {
    unsigned char hdr = WBT_CMD_REQ_GET_BLOCK_DONE;
    unsigned short s = a1;
    unsigned char *p1, *p2, *p3;
    MI_CpuCopy8(&hdr, dst, 1);
    p1 = dst + 1;
    MI_CpuCopy8(&s, p1, sizeof(u16));
    p2 = p1 + sizeof(u16);
    MI_CpuCopy8(&a2, p2, 1);
    p3 = p2 + 1;
    MI_CpuCopy8(&a3, p3, sizeof(u32));
    return (p3 + 4) - dst;
}

/* Write a RES_GET_BLOCK_DONE: command, targets, counter, block id.
 * Returns the packet length. */
int WBTi_WriteResGetBlockDonePacket(unsigned char *dst, unsigned short b, int c, int d) {
    unsigned char tag = WBT_CMD_RES_GET_BLOCK_DONE;
    short val = b;
    unsigned char *c1, *c2, *c3;
    MI_CpuCopy8(&tag, dst, 1);
    c1 = dst + 1;
    MI_CpuCopy8(&val, c1, sizeof(u16));
    c2 = c1 + sizeof(u16);
    MI_CpuCopy8(&c, c2, 1);
    c3 = c2 + 1;
    MI_CpuCopy8(&d, c3, sizeof(u32));
    return c3 + 4 - dst;
}

/* Write a REQ_USER_DATA: command, targets, counter, size, the 9 user-data bytes.
 * Returns the packet length. */
int WBTi_WriteReqUserDataPacket(unsigned char *dst, unsigned short a1, unsigned char a2, const void *a3,
                  unsigned char a4) {
    unsigned char hdr = WBT_CMD_REQ_USER_DATA;
    unsigned short s = a1;
    unsigned char *p1, *p2, *p3, *p4;
    MI_CpuCopy8(&hdr, dst, 1);
    p1 = dst + 1;
    MI_CpuCopy8(&s, p1, sizeof(u16));
    p2 = p1 + sizeof(u16);
    MI_CpuCopy8(&a2, p2, 1);
    p3 = p2 + 1;
    MI_CpuCopy8(&a4, p3, 1);
    p4 = p3 + 1;
    MI_CpuCopy8(a3, p4, WBT_SIZE_USER_DATA);
    return (p4 + WBT_SIZE_USER_DATA) - dst;
}

/* Write a RES_USER_DATA: command, targets, counter.
 * Returns the packet length. */
int WBTi_WriteResUserDataPacket(unsigned char *dst, unsigned short v, unsigned char b) {
    unsigned char tag = WBT_CMD_RES_USER_DATA;
    short val = v;
    unsigned char *c1, *c2;
    MI_CpuCopy8(&tag, dst, 1);
    c1 = dst + 1;
    MI_CpuCopy8(&val, c1, sizeof(u16));
    c2 = c1 + sizeof(u16);
    MI_CpuCopy8(&b, c2, 1);
    return c2 + 1 - dst;
}

int sLastSentSeqNo = -1;
int sLastSentBlockId = -1;
int sPrevSentSeqNo = -1;

/* The packet of block key to send for a request of packet val: for the block
 * sent last, step past the last two packets sent (wrapping, three tries). Block
 * list indexes (key < 1000) pass through; -1 for an unknown block. */
int WBTi_ChooseSendSeqNo(unsigned int key, int val) {
    int n;
    WBTBlockInfoList *node;
    int q;

    node = WBTi_GetBlockInfoListHead();
    if (key < WBT_BLOCK_ID_LIST_LIMIT)
        return val;

    while (node != 0) {
        if (node->data_info.id == key) {
            if (key == sLastSentBlockId) {
                n = 0;
                while (val == sLastSentSeqNo || val == sPrevSentSeqNo) {
                    val += 1;
                    q = WBTi_GetOwnPacketSize();
                    q = (node->data_info.block_size + q - 1) / WBTi_GetOwnPacketSize();
                    q -= 1;
                    if (val > q)
                        val = 0;
                    n += 1;
                    if (n > 2)
                        break;
                }
            }

            sLastSentBlockId = key;
            sPrevSentSeqNo = sLastSentSeqNo;
            sLastSentSeqNo = val;
            return val;
        }
        node = node->next;
    }

    return -1;
}

/* Address of packet idx of block id: in a COMMON block's data, or, for a list
 * index (id < 1000), in that list node itself (the GET_BLOCKINFO payload). */
char *WBTi_GetPacketData(unsigned int id, int idx) {
    WBTBlockInfoList *node = WBTi_GetBlockInfoListHead();

    if (id < WBT_BLOCK_ID_LIST_LIMIT) {
        unsigned int i = 0;
        for (;;) {
            if (i == id)
                return (char *)node + idx * WBTi_GetOwnPacketSize();
            i++;
            if (node != 0)
                node = node->next;
            else
                return 0;
        }
    }

    while (node != 0) {
        if (node->data_info.id == id) {
            char *base = node->data_ptr;
            return base + idx * WBTi_GetOwnPacketSize();
        }
        node = node->next;
    }

    return 0;
}

/* NitroSDK WBT: reset one peer's packet bitmap for a transfer of length
 * bytes into buffer: the packet count (length over the packet size,
 * rounded up), zeroed cursors, then the bitmap words cleared. */
void WBTi_InitPacketBitmap(WBTPacketBitmap *pkt, int length, unsigned int *bitmap, unsigned char *buffer) {
    int d = WBTi_GetPeerPacketSize();
    int r;
    pkt->length = length;
    pkt->next = 0;
    pkt->current = 0;
    pkt->recv_count = 0;
    pkt->count = length / d + (length % d != 0);
    pkt->bitmap = bitmap;
    pkt->buffer = buffer;
    r = WBT_CalcPacketbitmapSize(length);
    MI_CpuClear8(bitmap, r);
}

/* Whether packet i is marked received in the bitmap (WBTi_MarkPacketReceived sets the
 * bit). */
int WBTi_IsPacketReceived(WBTPacketBitmap *p, int i) {
    int w = p->bitmap[i >> 5];
    i = 1 << (i & WBT_BITMAP_BIT_MASK);
    return (w & i) != 0;
}

/* Mark packet value received: count it, remember it as the latest, and set
 * its bit. WBTi_ParsePacket calls it once WBTi_StorePacket has copied the packet
 * into the buffer. */
void WBTi_MarkPacketReceived(WBTPacketBitmap *pkt_bmp, int value) {
    pkt_bmp->recv_count += 1;
    pkt_bmp->current = value;

    pkt_bmp->bitmap[value >> 5] |= 1 << (value & WBT_BITMAP_BIT_MASK);
}

/* The next packet pkt_bmp still lacks, searching on from the one received
 * last (current) and wrapping at count; it is kept in next and returned, or
 * -1 once every bit is set. */
int WBTi_FindMissingPacket(WBTPacketBitmap *pkt_bmp) {
    int idx = pkt_bmp->current + 1;
    int start;
    int bit;
    unsigned int *word;
    if (idx >= pkt_bmp->count)
        idx = 0;
    word = pkt_bmp->bitmap + (idx >> 5);
    start = idx;
    bit = idx & WBT_BITMAP_BIT_MASK;
    /* found/fail gotos kept. The ROM leaves the loop with a forward branch over the found
       tail to the fail tail, laid out in label order (0x98). Measured: returning from
       inside the loop, with a for, a break or a do-while, 0x90; breaking to the found
       tail with `return -1` in the loop, 0x94 (the fail return lands straight after
       the loop); while (*word & (1 << bit)) with the fail return inside, 0xa0. */
    for (;;) {
        if (!(*word & (1 << bit)))
            goto found;
        idx++;
        if (idx < pkt_bmp->count) {
            bit++;
            if (bit > WBT_BITMAP_BIT_MASK) {
                bit = 0;
                word++;
            }
        } else {
            idx = 0;
            bit = 0;
            word = pkt_bmp->bitmap;
        }
        if (idx == start)
            goto fail;
    }
found:
    pkt_bmp->next = idx;
    return idx;
fail:
    return -1;
}

/* Copy packet idx (the last one may be short) from dst into the bitmap's
 * receive buffer; 0 if idx is past the packet count. */
int WBTi_StorePacket(WBTPacketBitmap *pkt_bmp, int idx, const void *dst) {
    int n = WBTi_GetPeerPacketSize();
    int cnt = pkt_bmp->count;
    unsigned char *base = pkt_bmp->buffer;
    if (idx < cnt) {
        if (idx == cnt - 1) {
            int rem = pkt_bmp->length % n;
            if (rem != 0)
                MI_CpuCopy8(dst, base + idx * n, rem);
            else
                MI_CpuCopy8(dst, base + idx * n, n);
        } else {
            MI_CpuCopy8(dst, base + idx * n, n);
        }
    } else {
        return 0;
    }
    return 1;
}

/* NitroSDK WBT (wireless block transfer): this raises a system callback for
 * the command a peer sent. `work` is the WBT work area; its system command
 * block (system_cmd, +0x138) is a WBTCommand, named here after the SDK's
 * fields, and `sel` is the peer's command type (PREPARE_SEND_DATA is always
 * raised). The block's command is SYSTEM_CALLBACK.
 *
 * The 0x68-byte per-peer record (peer[], +0x1d4) holds what WBTi_ParsePacket
 * parsed out of that peer's packet; its fields are named after the callback
 * fields they feed. The views are in private/arm9_wbt.h. */
void WBTi_NotifySystemCallback(WBTWork *work, int sel, int idx, s16 a3) {
    WBTPeerRecord *c = &work->peer[idx];
    WBTCommand *o = &work->system_cmd;

    if (sel != WBT_CMD_PREPARE_SEND_DATA && c->cmd_counter == c->last_cmd_counter)
        return;

    o->command = WBT_CMD_SYSTEM_CALLBACK;
    o->peer_bmp = (1 << idx);
    c->last_cmd_counter = c->cmd_counter;
    o->peer_cmd_counter = c->cmd_counter;
    o->result = a3;

    switch (sel) {
    case WBT_CMD_REQ_GET_BLOCK_DONE:
        o->u.blockdone.block_id = c->block_id;
        break;
    case WBT_CMD_REQ_SYNC:
        o->u.sync.num_of_list = c->num_of_list;
        o->u.sync.peer_packet_size = c->peer_packet_size;
        o->u.sync.my_packet_size = c->my_packet_size;
        break;
    case WBT_CMD_REQ_USER_DATA: {
        u8 v = c->user_data_size;
        if (v > WBT_SIZE_USER_DATA) {
            o->u.user_data.size = 0;
            break;
        }
        o->u.user_data.size = v;
        MI_CpuCopy8(c->user_data, o->u.user_data.data, o->u.user_data.size);
    } break;
    case WBT_CMD_SYSTEM_CALLBACK:
    case WBT_CMD_REQ_ERROR:
        break;
    }

    o->event = sel;
    {
        WBTCallback fn = o->callback;
        if (fn)
            fn(o);
    }
}

/* NitroSDK WBT: peer r2 replied to the running command (self->cmd) with
 * event r1. When the reply carries the command's counter, drop the peer from
 * target_bmp, copy RES_SYNC's sync sizes out of the peer's record and raise the
 * command's callback; once no target is left the command slot is cleared. */
void WBTi_NotifyCommandResponse(WBTWork *self, int r1, int r2) {
    WBTPeerRecord *e = &self->peer[r2];
    unsigned short mask = 1 << r2;

    self->cmd.peer_bmp = mask;
    if (self->cmd.my_cmd_counter != e->cmd_counter)
        return;
    self->cmd.peer_cmd_counter = e->cmd_counter;
    if ((self->cmd.target_bmp & mask) != 0) {
        self->cmd.target_bmp &= ~mask;

        switch (r1) {
        case WBT_CMD_REQ_NONE:
        case WBT_CMD_REQ_WAIT:
        case WBT_CMD_REQ_SYNC:
        case WBT_CMD_REQ_GET_BLOCK:
        case WBT_CMD_RES_GET_BLOCK:
        case WBT_CMD_REQ_GET_BLOCKINFO:
        case WBT_CMD_RES_GET_BLOCKINFO:
        case WBT_CMD_REQ_GET_BLOCK_DONE:
        case WBT_CMD_RES_GET_BLOCK_DONE:
        case WBT_CMD_REQ_USER_DATA:
        case WBT_CMD_RES_USER_DATA:
            break;
        case WBT_CMD_RES_SYNC:
            self->cmd.u.sync.num_of_list = e->num_of_list;
            self->cmd.u.sync.peer_packet_size = e->peer_packet_size;
            self->cmd.u.sync.my_packet_size = e->my_packet_size;
            break;
        }

        self->cmd.event = r1;
        if (self->cmd.callback != 0) {
            self->cmd.callback(&self->cmd);
        }
    }
    if (self->cmd.target_bmp == 0)
        self->cmd.command = WBT_CMD_REQ_NONE;
}

/* Whether this console's aid is set in a packet's target bitmap. */
static inline int IsTargeted(u16 bmp) {
    if (WBT_GetOwnAid() == -1) {
        return 0;
    } else if (bmp & (1 << WBT_GetOwnAid())) {
        return 1;
    } else {
        return 0;
    }
}

/* NitroSDK WBT (wireless block transfer): parse one peer's packet into its
 * 0x68-byte record (peer[aid], +0x1d4) and act on it. buf is the packet,
 * size its length; returns the bytes consumed. The parse runs as a field
 * state machine: command (1), target bitmap (2), command counter (3), then by
 * command the list count (4), packet sizes (5), block id (7), sequence number
 * (8), user-data size (10) and the payload address (9). state goes 1 while
 * parsing and 2 once the record is complete. The record's recv is the
 * per-peer packet bitmap that WBTi_IsPacketReceived / WBTi_StorePacket / WBTi_MarkPacketReceived
 * test, store and mark. The views are in private/arm9_wbt.h. */
int WBTi_ParsePacket(WBTWork *work, int aid, int buf, int size) {
    int consumed;
    int field;
    WBTPeerRecord *peer;
    const u8 *cur;
    WBTPeerRecv *recv;

    peer = &work->peer[aid];
    field = 1;
    recv = &work->peer[aid].recv;
    consumed = 0;
    cur = (const u8 *)buf;
    peer->state = 1;
    if (size == 0) {
        return 0;
    }
    if (size > 0) {
        do {
            switch (field) {
            case 1:
                MI_CpuCopy8(cur, &peer->command, 1);
                cur += 1;
                consumed += 1;
                field = WBT_FIELD_TARGET_BMP;
                break;
            case WBT_FIELD_TARGET_BMP:
                MI_CpuCopy8(cur, &peer->target_bmp, sizeof(u16));
                cur += sizeof(u16);
                consumed += sizeof(u16);
                if (!IsTargeted(peer->target_bmp)) {
                    return consumed;
                }
                field = WBT_FIELD_COUNTER;
                break;
            case WBT_FIELD_COUNTER: {
                u8 cmd;
                MI_CpuCopy8(cur, &peer->cmd_counter, 1);
                cmd = peer->command;
                cur += 1;
                consumed += 1;
                switch (cmd) {
                case 1:
                    return consumed;
                case WBT_CMD_REQ_SYNC:
                    field = WBT_FIELD_PACKET_SIZES;
                    break;
                case WBT_CMD_RES_SYNC:
                    field = WBT_FIELD_NUM_OF_LIST;
                    break;
                case WBT_CMD_RES_USER_DATA:
                    if (work->cmd.command == WBT_CMD_REQ_USER_DATA) {
                        WBTi_NotifyCommandResponse(work, cmd, aid);
                    }
                    return consumed;
                case WBT_CMD_REQ_USER_DATA:
                    field = WBT_FIELD_USER_DATA_SIZE;
                    break;
                default:
                case 0:
                case WBT_CMD_REQ_GET_BLOCK:
                case WBT_CMD_RES_GET_BLOCK:
                case WBT_CMD_REQ_GET_BLOCKINFO:
                case WBT_CMD_RES_GET_BLOCKINFO:
                case WBT_CMD_REQ_GET_BLOCK_DONE:
                case WBT_CMD_RES_GET_BLOCK_DONE:
                    field = WBT_FIELD_BLOCK_ID;
                    break;
                }
                break;
            }
            case WBT_FIELD_USER_DATA_SIZE:
                MI_CpuCopy8(cur, &peer->user_data_size, 1);
                cur += 1;
                consumed += 1;
                field = WBT_FIELD_USER_DATA;
                break;
            case WBT_FIELD_USER_DATA:
                peer->user_data = cur;
                WBTi_NotifySystemCallback(work, peer->command, aid, 0);
                peer->state = WBT_PEER_STATE_COMPLETE;
                return consumed + WBT_SIZE_USER_DATA;
            case WBT_FIELD_NUM_OF_LIST:
                MI_CpuCopy8(cur, &peer->num_of_list, sizeof(u16));
                cur += sizeof(u16);
                consumed += sizeof(u16);
                if (peer->command == WBT_CMD_RES_SYNC) {
                    field = WBT_FIELD_PACKET_SIZES;
                }
                break;
            case WBT_FIELD_PACKET_SIZES: {
                u8 cmd;
                MI_CpuCopy8(cur, &peer->peer_packet_size, sizeof(u16));
                MI_CpuCopy8(cur + sizeof(u16), &peer->my_packet_size, sizeof(u16));
                if (WBT_GetOwnAid() != 0) {
                    WBTi_SetOwnPacketSize(peer->my_packet_size);
                    WBTi_SetPeerPacketSize(peer->peer_packet_size);
                }
                cmd = peer->command;
                switch (cmd) {
                case WBT_CMD_REQ_SYNC:
                    WBTi_NotifySystemCallback(work, cmd, aid, 0);
                    peer->state = WBT_PEER_STATE_COMPLETE;
                    return consumed + WBT_SYNC_SIZES_LEN;
                case WBT_CMD_RES_SYNC:
                    if (work->cmd.command == WBT_CMD_REQ_SYNC) {
                        WBTi_NotifyCommandResponse(work, cmd, aid);
                    }
                    return consumed + WBT_SYNC_SIZES_LEN;
                default:
                    WBTi_NotifySystemCallback(work, WBT_CMD_RES_ERROR, aid, WBT_RESULT_BAD_COMMAND);
                    return consumed + WBT_SYNC_SIZES_LEN;
                }
            }
            case WBT_FIELD_BLOCK_ID: {
                u8 cmd;
                MI_CpuCopy8(cur, &peer->block_id, sizeof(u32));
                cmd = peer->command;
                cur += sizeof(u32);
                consumed += sizeof(u32);
                switch (cmd) {
                case WBT_CMD_REQ_GET_BLOCK_DONE:
                    WBTi_NotifySystemCallback(work, cmd, aid, 0);
                    peer->state = WBT_PEER_STATE_COMPLETE;
                    return consumed;
                case WBT_CMD_RES_GET_BLOCK_DONE: {
                    int cur_cmd = work->cmd.command;
                    if (cur_cmd == WBT_CMD_REQ_GET_BLOCK) {
                        if (work->cmd.u.get.block_id == peer->block_id) {
                            WBTi_NotifyCommandResponse(work, WBT_CMD_RES_GET_BLOCK, aid);
                        }
                    } else if (cur_cmd == WBT_CMD_REQ_GET_BLOCKINFO && work->cmd.u.get.block_id == peer->block_id) {
                        WBTi_NotifyCommandResponse(work, WBT_CMD_RES_GET_BLOCKINFO, aid);
                    }
                    return consumed;
                }
                case WBT_CMD_REQ_GET_BLOCK:
                case WBT_CMD_RES_GET_BLOCK:
                case WBT_CMD_REQ_GET_BLOCKINFO:
                case WBT_CMD_RES_GET_BLOCKINFO:
                    field = WBT_FIELD_SEQ_NO;
                    break;
                default:
                case 0:
                case 1:
                case WBT_CMD_REQ_SYNC:
                case WBT_CMD_RES_SYNC:
                    WBTi_NotifySystemCallback(work, WBT_CMD_RES_ERROR, aid, WBT_RESULT_BAD_COMMAND);
                    break;
                }
                break;
            }
            case WBT_FIELD_SEQ_NO: {
                u8 cmd;
                MI_CpuCopy8(cur, &peer->seq_no, sizeof(u32));
                cmd = peer->command;
                cur += sizeof(u32);
                consumed += sizeof(u32);
                switch (cmd) {
                case WBT_CMD_REQ_GET_BLOCK:
                case WBT_CMD_REQ_GET_BLOCKINFO:
                    peer->state = WBT_PEER_STATE_COMPLETE;
                    return consumed;
                case WBT_CMD_RES_GET_BLOCK:
                case WBT_CMD_RES_GET_BLOCKINFO: {
                    int cur_cmd;
                    peer->user_data = cur;
                    cur_cmd = work->cmd.command;
                    if ((cur_cmd == WBT_CMD_REQ_GET_BLOCK || cur_cmd == WBT_CMD_REQ_GET_BLOCKINFO) &&
                        peer->block_id == work->cmd.u.get.block_id &&
                        (work->cmd.target_bmp & (u16)(1 << aid)) &&
                        WBTi_IsPacketReceived(&recv->pkt_bmp, peer->seq_no) == 0) {
                        if (WBTi_StorePacket(&recv->pkt_bmp, peer->seq_no, peer->user_data) == 1) {
                            WBTi_MarkPacketReceived(&recv->pkt_bmp, peer->seq_no);
                        } else {
                            WBTi_NotifySystemCallback(work, WBT_CMD_RES_ERROR, aid, WBT_RESULT_STORE_FAILED);
                        }
                    }
                    return consumed;
                }
                default:
                case 0:
                case 1:
                case WBT_CMD_REQ_SYNC:
                case WBT_CMD_RES_SYNC:
                    WBTi_NotifySystemCallback(work, WBT_CMD_RES_ERROR, aid, WBT_RESULT_BAD_COMMAND);
                    break;
                }
                break;
            }
            default:
            case 0:
            case 6:
                WBTi_NotifySystemCallback(work, WBT_CMD_RES_ERROR, aid, WBT_RESULT_BAD_FIELD);
                break;
            }
        } while (consumed < size);
    }
    WBTi_NotifySystemCallback(work, WBT_CMD_RES_ERROR, aid, WBT_RESULT_TRUNCATED);
    return consumed;
}

/* Reply RES_SYNC to peer aid's complete REQ_SYNC, and consume the record. */
int WBTi_TryResSync(WBTWork *work, int aid, void *buf, int size) {
    WBTPeerRecord *peer;
    unsigned short mask;
    int a, b, c, r;

    r = 0;
    peer = &work->peer[aid];
    mask = (1 << aid);
    if (peer->state == WBT_PEER_STATE_COMPLETE && peer->command == WBT_CMD_REQ_SYNC) {
        a = WBT_NumOfRegisteredBlock();
        b = WBTi_GetOwnPacketSize();
        c = WBTi_GetPeerPacketSize();
        r = WBTi_WriteResSyncPacket(buf, mask, peer->cmd_counter, a, b, c);
        peer->state = 1;
    }
    return r;
}

/* NitroSDK WBT: when peer[idx]'s parsed record is a complete
 * REQ_GET_BLOCK_DONE, write the RES_GET_BLOCK_DONE reply (WBTi_WriteResGetBlockDonePacket) for that peer's bit, command counter and block id,
 * and mark the record consumed. */
int WBTi_TryResGetBlockDone(WBTWork *work, int idx, void *buf, int size) {
    WBTPeerRecord *e;
    unsigned short bit;
    int r;
    e = &work->peer[idx];
    bit = (unsigned short)(1 << idx);
    r = 0;
    if (e->state == WBT_PEER_STATE_COMPLETE) {
        if (e->command == WBT_CMD_REQ_GET_BLOCK_DONE) {
            r = WBTi_WriteResGetBlockDonePacket(buf, bit, e->cmd_counter, e->block_id);
            e->state = 1;
        }
    }
    return r;
}

/* Reply RES_USER_DATA to peer aid's complete REQ_USER_DATA, and consume the record. */
int WBTi_TryResUserData(WBTWork *work, int aid, void *buf, int size) {
    WBTPeerRecord *peer = &work->peer[aid];
    unsigned short mask = (1 << aid);
    int ret = 0;
    if (peer->state == WBT_PEER_STATE_COMPLETE && peer->command == WBT_CMD_REQ_USER_DATA) {
        ret = WBTi_WriteResUserDataPacket(buf, mask, peer->cmd_counter);
        peer->state = 1;
    }
    return ret;
}

/* NitroSDK WBT: answer a peer's completed GET_BLOCK request (REQ_GET_BLOCK)
 * with one packet of the block. A COMMON block's packet comes straight from
 * the registered data (WBTi_GetPacketData); a USER block's comes from the
 * application, through a PREPARE_SEND_DATA (0xd) system callback on
 * system_cmd. Views are private/arm9_wbt.h's. */
int WBTi_TryResGetBlock(WBTWork *work, int idx, void *buf, int size) {
    int r6 = 0;
    WBTCommand *sys = &work->system_cmd;
    WBTPeerRecord *e = &work->peer[idx];
    if (e->state == WBT_PEER_STATE_COMPLETE) {
        u16 r7;
        if (WBT_GetOwnAid() == 0)
            r7 = WBT_TARGET_BMP_PEERS;
        else
            r7 = 1;
        if (e->command == WBT_CMD_REQ_GET_BLOCK) {
            WBTBlockInfoList *node = WBTi_FindBlockInfo(e->block_id);
            if (node != 0) {
                int v = WBTi_ChooseSendSeqNo(e->block_id, e->seq_no);
                if (node->block_type == WBT_BLOCK_LIST_TYPE_COMMON) {
                    char *data = WBTi_GetPacketData(e->block_id, v);
                    if (data == 0) {
                        r6 = WBTi_WriteResGetBlockPacket(buf, r7, e->cmd_counter, e->block_id, e->seq_no, 0, 0);
                    } else {
                        r6 = WBTi_WriteResGetBlockPacket(buf, r7, e->cmd_counter, e->block_id, v, data,
                                           WBTi_GetOwnPacketSize());
                    }
                } else if (node->block_type == WBT_BLOCK_LIST_TYPE_USER) {
                    sys->u.prepare_send_data.block_id = e->block_id;
                    sys->u.prepare_send_data.block_seq_no = v;
                    sys->u.prepare_send_data.own_packet_size = WBTi_GetOwnPacketSize();
                    sys->u.prepare_send_data.data_ptr = 0;
                    WBTi_NotifySystemCallback(work, WBT_CMD_PREPARE_SEND_DATA, idx, 0);
                    if (sys->u.prepare_send_data.data_ptr != 0) {
                        r6 = WBTi_WriteResGetBlockPacket(buf, r7, e->cmd_counter,
                                           sys->u.prepare_send_data.block_id,
                                           sys->u.prepare_send_data.block_seq_no,
                                           sys->u.prepare_send_data.data_ptr,
                                           sys->u.prepare_send_data.own_packet_size);
                    }
                }
            }
            e->state = 1;
        }
    }
    return r6;
}

/* Reply one packet of the asked block-list entry to peer idx's complete
 * REQ_GET_BLOCKINFO, and consume the record. */
int WBTi_TryResGetBlockInfo(WBTWork *work, int idx, void *buf, int size) {
    WBTPeerRecord *e = &work->peer[idx];
    int r7 = 0;
    if (e->state == WBT_PEER_STATE_COMPLETE) {
        u16 r5;
        if (WBT_GetOwnAid() == 0)
            r5 = WBT_TARGET_BMP_ALL;
        else
            r5 = 1;
        if (e->command == WBT_CMD_REQ_GET_BLOCKINFO) {
            int r8 = WBTi_ChooseSendSeqNo(e->block_id, e->seq_no);
            char *data = WBTi_GetPacketData(e->block_id, r8);
            if (data == 0) {
                r7 = WBTi_WriteResGetBlockInfoPacket(buf, r5, e->cmd_counter, e->block_id, e->seq_no, 0, 0);
            } else {
                int t = WBTi_GetOwnPacketSize();
                r7 = WBTi_WriteResGetBlockInfoPacket(buf, r5, e->cmd_counter, e->block_id, r8, data, t);
            }
            e->state = 1;
        }
    }
    return r7;
}

/* NitroSDK WBT: write the running command's next request packet into buf.
 * SYNC and USER_DATA resend the request. GET_BLOCK and GET_BLOCKINFO ask each
 * target peer for the next packet its receive bitmap still lacks
 * (WBTi_FindMissingPacket), or send it REQ_GET_BLOCK_DONE (WBTi_WriteReqGetBlockDonePacket) once none
 * is missing. The receive state steps a whole peer record at a time, as in
 * WBTi_StartQueuedCommand: indexing work->peer[i] swaps two loop registers, and
 * stepping a WBTPeerRecord pointer adds 0x24 before each call. */
int WBTi_ContinueCommand(WBTWork *work, void *buf, int size) {
    int ret = 0;
    int i;

    switch (work->cmd.command) {
    case WBT_CMD_REQ_SYNC:
        ret = WBTi_WriteReqSyncPacket(buf, work->cmd.target_bmp, work->cmd.my_cmd_counter, WBTi_GetOwnPacketSize(),
                            WBTi_GetPeerPacketSize());
        break;
    case WBT_CMD_REQ_GET_BLOCK:
    case WBT_CMD_REQ_GET_BLOCKINFO: {
        WBTPeerRecv *recv = &work->peer[0].recv;
        for (i = 0; i < WBT_MAX_PEERS; i++, recv = (WBTPeerRecv *)((char *)recv + sizeof(WBTPeerRecord))) {
            int bit = 1 << i;
            if (work->cmd.target_bmp & (u16)bit) {
                int v = WBTi_FindMissingPacket(&recv->pkt_bmp);
                if (v == -1) {
                    ret =
                        WBTi_WriteReqGetBlockDonePacket(buf, bit, work->cmd.my_cmd_counter, work->cmd.u.get.block_id);
                } else {
                    u16 mask = work->cmd.target_bmp;
                    if (work->cmd.command == WBT_CMD_REQ_GET_BLOCK)
                        ret = WBTi_WriteReqGetBlockPacket(buf, mask, work->cmd.my_cmd_counter,
                                            work->cmd.u.get.block_id, v);
                    else
                        ret = WBTi_WriteReqGetBlockInfoPacket(buf, mask, work->cmd.my_cmd_counter,
                                            work->cmd.u.get.block_id, v);
                }
                if (ret != 0)
                    return ret;
            }
        }
        break;
    }
    case WBT_CMD_REQ_USER_DATA:
        ret = WBTi_WriteReqUserDataPacket(buf, work->cmd.target_bmp, work->cmd.my_cmd_counter,
                            work->cmd.u.user_data.data, work->cmd.u.user_data.size);
        break;
    }
    return ret;
}

/* NitroSDK WBT (wireless block transfer): start the command the application
 * queued. When no command is running (cmd.command == 0) and one is queued,
 * the queued 0x9c-byte WBTCommand is copied over the running one, given the
 * next command counter, and its first request is sent; the queue slot is then
 * cleared. Commands: 2 REQ_SYNC, 4 REQ_GET_BLOCK, 6 REQ_GET_BLOCKINFO,
 * 10 REQ_USER_DATA. A block (or block-info) request first resets each target
 * peer's receive bitmap: GET_BLOCK into the caller's buffer and bitmap
 * tables, GET_BLOCKINFO into the peer record's own bitmap words.
 * The WBTCommand / WBTWork views are in private/arm9_wbt.h. */

int WBTi_StartQueuedCommand(WBTWork *work, void *buf, int size) {
    int t;
    int ret = 0;
    WBTCommand *st = (WBTCommand *)((long long)(unsigned int)&work->queued_cmd);
    int b;
    int i;
    WBTPeerRecv *recv;
    if (work->cmd.command != WBT_CMD_REQ_NONE)
        return ret;
    if (st->command == WBT_CMD_REQ_NONE)
        return ret;
    WBTi_NextCommandCounter();
    t = WBTi_GetCommandCounter();
    switch (st->command) {
    case WBT_CMD_REQ_SYNC:
        MI_CpuCopy32(st, &work->cmd, sizeof(WBTCommand));
        work->cmd.my_cmd_counter = t;
        ret = WBTi_GetOwnPacketSize();
        b = WBTi_GetPeerPacketSize();
        ret = WBTi_WriteReqSyncPacket(buf, work->cmd.target_bmp, work->cmd.my_cmd_counter, ret, b);
        break;
    case WBT_CMD_REQ_GET_BLOCKINFO:
        MI_CpuCopy32(st, &work->cmd, sizeof(WBTCommand));
        work->cmd.my_cmd_counter = t;
        recv = &work->peer[0].recv;
        for (i = 0; i < WBT_MAX_PEERS; i++, recv = (WBTPeerRecv *)((char *)recv + sizeof(WBTPeerRecord))) {
            if ((work->cmd.target_bmp >> i) & 1)
                WBTi_InitPacketBitmap(&recv->pkt_bmp, work->cmd.u.get.recv_data_size, recv->blockinfo_bits,
                              work->cmd.u.get.recv_buf_table[i]);
        }
        if (((WBTCommand *)((unsigned int)&work->queued_cmd))->command == WBT_CMD_REQ_GET_BLOCK)
            ret = WBTi_WriteReqGetBlockPacket(buf, work->cmd.target_bmp, work->cmd.my_cmd_counter,
                                work->cmd.u.get.block_id, 0);
        else
            ret = WBTi_WriteReqGetBlockInfoPacket(buf, work->cmd.target_bmp, work->cmd.my_cmd_counter,
                                work->cmd.u.get.block_id, 0);
        break;
    case WBT_CMD_REQ_GET_BLOCK:
        MI_CpuCopy32(st, &work->cmd, sizeof(WBTCommand));
        work->cmd.my_cmd_counter = t;
        recv = &work->peer[0].recv;
        for (i = 0; i < WBT_MAX_PEERS; i++, recv = (WBTPeerRecv *)((char *)recv + sizeof(WBTPeerRecord))) {
            if ((work->cmd.target_bmp >> i) & 1)
                WBTi_InitPacketBitmap(&recv->pkt_bmp, work->cmd.u.get.recv_data_size,
                              work->cmd.u.get.pkt_bmp_table[i], work->cmd.u.get.recv_buf_table[i]);
        }
        if (((WBTCommand *)((unsigned int)&work->queued_cmd))->command == WBT_CMD_REQ_GET_BLOCK)
            ret = WBTi_WriteReqGetBlockPacket(buf, work->cmd.target_bmp, work->cmd.my_cmd_counter,
                                work->cmd.u.get.block_id, 0);
        else
            ret = WBTi_WriteReqGetBlockInfoPacket(buf, work->cmd.target_bmp, work->cmd.my_cmd_counter,
                                work->cmd.u.get.block_id, 0);
        break;
    case WBT_CMD_REQ_USER_DATA:
        MI_CpuCopy32(st, &work->cmd, sizeof(WBTCommand));
        work->cmd.my_cmd_counter = t;
        ret = WBTi_WriteReqUserDataPacket(buf, work->cmd.target_bmp, work->cmd.my_cmd_counter,
                            work->cmd.u.user_data.data, work->cmd.u.user_data.size);
        break;
    }
    ((WBTCommand *)((unsigned int)&work->queued_cmd))->command = WBT_CMD_REQ_NONE;
    return ret;
}
