#include "base_types.h"
#include "nitro/mi/mi_memory_ops.h"
#include "nitro/wbt/wbt_internal.h"
#include "nitro/wbt/wbt_interface.h"

#define WBT_FIELD_COMMAND        1
#define WBT_FIELD_TARGET_BMP     2
#define WBT_FIELD_COUNTER        3
#define WBT_FIELD_NUM_OF_LIST    4
#define WBT_FIELD_PACKET_SIZES   5
#define WBT_FIELD_BLOCK_ID       7
#define WBT_FIELD_SEQ_NO         8
#define WBT_FIELD_USER_DATA      9
#define WBT_FIELD_USER_DATA_SIZE 10
#define WBT_BLOCK_ID_LIST_LIMIT  1000
#define WBT_PEER_STATE_COMPLETE 2
#define WBT_RESULT_BAD_COMMAND  3
#define WBT_RESULT_BAD_FIELD    4
#define WBT_RESULT_TRUNCATED    5
#define WBT_RESULT_STORE_FAILED 6
#define WBT_SYNC_SIZES_LEN      4

int WBTi_StartQueuedCommand(WBTWork* work, void* buf, int size);
int WBTi_ContinueCommand(WBTWork* work, void* buf, int size);
int WBTi_TryResGetBlockInfo(WBTWork* work, int index, void* buf, int size);
int WBTi_TryResGetBlock(WBTWork* work, int index, void* buf, int size);
int WBTi_TryResUserData(WBTWork* work, int aid, void* buf, int size);
int WBTi_TryResGetBlockDone(WBTWork* work, int index, void* buf, int size);
int WBTi_TryResSync(WBTWork* work, int aid, void* buf, int size);
int WBTi_ParsePacket(WBTWork* work, int aid, int buf, int size);
void WBTi_NotifyCommandResponse(WBTWork* wbt_work, int wbt_result, int r2);
void WBTi_NotifySystemCallback(WBTWork* work, int sel, int index, s16 a3);
int WBTi_StorePacket(WBTPacketBitmap* pkt_bmp, int index, const void* dest);
int WBTi_FindMissingPacket(WBTPacketBitmap* pkt_bmp);
void WBTi_MarkPacketReceived(WBTPacketBitmap* pkt_bmp, int value);
int WBTi_IsPacketReceived(WBTPacketBitmap* p, int i);
void WBTi_InitPacketBitmap(WBTPacketBitmap* packet, int length, unsigned int* bitmap, unsigned char* buffer);
char* WBTi_GetPacketData(unsigned int id, int index);
int WBTi_ChooseSendSeqNo(unsigned int key, int val);
int WBTi_WriteResUserDataPacket(unsigned char* dest, unsigned short v, unsigned char b);
int WBTi_WriteReqUserDataPacket(
        unsigned char* dest, unsigned short a1, unsigned char a2, const void* a3, unsigned char a4
);
int WBTi_WriteResGetBlockDonePacket(unsigned char* dest, unsigned short b, int c, int d);
int WBTi_WriteReqGetBlockDonePacket(unsigned char* dest, unsigned short a1, unsigned char a2, unsigned int a3);
int WBTi_WriteResGetBlockInfoPacket(u8* dest, u16 a, u8 b, int c, int d, const void* p, int num_items);
int WBTi_WriteReqGetBlockInfoPacket(
        unsigned char* dest, unsigned short a1, unsigned char a2, unsigned int a3, unsigned int a4
);
int WBTi_WriteResGetBlockPacket(u8* dest, u16 a, u8 b, int c, int d, const void* p, int num_items);
int WBTi_WriteReqGetBlockPacket(
        unsigned char* dest, unsigned short a1, unsigned char a2, unsigned int a3, unsigned int a4
);
int WBTi_WriteResSyncPacket(
        unsigned char* dest, unsigned short a1, unsigned char a2, short a3, int a4, int a5
);
int WBTi_WriteReqSyncPacket(unsigned char* dest, unsigned short b, unsigned char c, int d, int e);
int WBTi_WriteReqWaitPacket(void* dest, unsigned short b, char c);

WBTBlockInfoList* WBTi_FindBlockInfo(int key);
WBTBlockInfoList* WBTi_GetBlockInfoListHead(void);
void WBTi_SetOwnPacketSize(int v);
void WBTi_SetPeerPacketSize(int v);
int WBTi_GetOwnPacketSize(void);
int WBTi_GetPeerPacketSize(void);
void WBTi_NextCommandCounter(void);
int WBTi_GetCommandCounter(void);

int WBTi_WriteReqWaitPacket(void* dest, unsigned short b, char c)
{
    char* p;
    char* q;
    unsigned char one = 1;
    unsigned short s = b;
    MI_CpuCopy8(&one, dest, 1);
    p = dest + 1;
    MI_CpuCopy8(&s, p, sizeof(u16));
    q = p + sizeof(u16);
    MI_CpuCopy8(&c, q, 1);
    return q + 1 - dest;
}

int WBTi_WriteReqSyncPacket(unsigned char* dest, unsigned short b, unsigned char c, int d, int e)
{
    unsigned char tag = WBT_CMD_REQ_SYNC;
    short val = b;
    unsigned char *p1, *p2, *p3, *p4;
    MI_CpuCopy8(&tag, dest, 1);
    p1 = dest + 1;
    MI_CpuCopy8(&val, p1, sizeof(u16));
    p2 = p1 + sizeof(u16);
    MI_CpuCopy8(&c, p2, 1);
    p3 = p2 + 1;
    MI_CpuCopy8(&d, p3, sizeof(u16));
    p4 = p3 + sizeof(u16);
    MI_CpuCopy8(&e, p4, sizeof(u16));
    return (p4 + sizeof(u16)) - dest;
}

int WBTi_WriteResSyncPacket(unsigned char* dest, unsigned short a1, unsigned char a2, short a3, int a4, int a5)
{
    unsigned char hdr = WBT_CMD_RES_SYNC;
    unsigned short s = a1;
    unsigned char *p1, *p2, *p3, *p4, *p5;
    MI_CpuCopy8(&hdr, dest, 1);
    p1 = dest + 1;
    MI_CpuCopy8(&s, p1, sizeof(u16));
    p2 = p1 + sizeof(u16);
    MI_CpuCopy8(&a2, p2, 1);
    p3 = p2 + 1;
    MI_CpuCopy8(&a3, p3, sizeof(u16));
    p4 = p3 + sizeof(u16);
    MI_CpuCopy8(&a4, p4, sizeof(u16));
    p5 = p4 + sizeof(u16);
    MI_CpuCopy8(&a5, p5, sizeof(u16));
    return (p5 + sizeof(u16)) - dest;
}

int WBTi_WriteReqGetBlockPacket(
        unsigned char* dest, unsigned short a1, unsigned char a2, unsigned int a3, unsigned int a4
)
{
    unsigned char hdr = WBT_CMD_REQ_GET_BLOCK;
    unsigned short s = a1;
    unsigned char *p1, *p2, *p3, *p4;
    MI_CpuCopy8(&hdr, dest, 1);
    p1 = dest + 1;
    MI_CpuCopy8(&s, p1, sizeof(u16));
    p2 = p1 + sizeof(u16);
    MI_CpuCopy8(&a2, p2, 1);
    p3 = p2 + 1;
    MI_CpuCopy8(&a3, p3, sizeof(u32));
    p4 = p3 + sizeof(u32);
    MI_CpuCopy8(&a4, p4, sizeof(u32));
    return (p4 + sizeof(u32)) - dest;
}

int WBTi_WriteResGetBlockPacket(u8* dest, u16 a, u8 b, int c, int d, const void* p, int num_items)
{
    u32 len;
    u8 kind = WBT_CMD_RES_GET_BLOCK;
    u16 a16 = a;
    u8 *p1, *p2, *p3, *p4, *p5;
    MI_CpuCopy8(&kind, dest, 1);
    p1 = dest + 1;
    MI_CpuCopy8(&a16, p1, sizeof(u16));
    p2 = p1 + sizeof(u16);
    MI_CpuCopy8(&b, p2, 1);
    p3 = p2 + 1;
    MI_CpuCopy8(&c, p3, sizeof(u32));
    p4 = p3 + sizeof(u32);
    MI_CpuCopy8(&d, p4, sizeof(u32));
    p5 = p4 + sizeof(u32);
    len = num_items;
    MI_CpuCopy8(p, p5, len);
    return (p5 + len) - dest;
}

int WBTi_WriteReqGetBlockInfoPacket(
        unsigned char* dest, unsigned short a1, unsigned char a2, unsigned int a3, unsigned int a4
)
{
    unsigned char hdr = WBT_CMD_REQ_GET_BLOCKINFO;
    unsigned short s = a1;
    unsigned char *p1, *p2, *p3, *p4;
    MI_CpuCopy8(&hdr, dest, 1);
    p1 = dest + 1;
    MI_CpuCopy8(&s, p1, sizeof(u16));
    p2 = p1 + sizeof(u16);
    MI_CpuCopy8(&a2, p2, 1);
    p3 = p2 + 1;
    MI_CpuCopy8(&a3, p3, sizeof(u32));
    p4 = p3 + sizeof(u32);
    MI_CpuCopy8(&a4, p4, sizeof(u32));
    return (p4 + sizeof(u32)) - dest;
}

int WBTi_WriteResGetBlockInfoPacket(u8* dest, u16 a, u8 b, int c, int d, const void* p, int num_items)
{
    u32 len;
    u8 kind = WBT_CMD_RES_GET_BLOCKINFO;
    u16 a16 = a;
    u8 *p1, *p2, *p3, *p4, *p5;
    MI_CpuCopy8(&kind, dest, 1);
    p1 = dest + 1;
    MI_CpuCopy8(&a16, p1, sizeof(u16));
    p2 = p1 + sizeof(u16);
    MI_CpuCopy8(&b, p2, 1);
    p3 = p2 + 1;
    MI_CpuCopy8(&c, p3, sizeof(u32));
    p4 = p3 + sizeof(u32);
    MI_CpuCopy8(&d, p4, sizeof(u32));
    p5 = p4 + sizeof(u32);
    len = num_items;
    MI_CpuCopy8(p, p5, len);
    return (p5 + len) - dest;
}

int WBTi_WriteReqGetBlockDonePacket(unsigned char* dest, unsigned short a1, unsigned char a2, unsigned int a3)
{
    unsigned char hdr = WBT_CMD_REQ_GET_BLOCK_DONE;
    unsigned short s = a1;
    unsigned char *p1, *p2, *p3;
    MI_CpuCopy8(&hdr, dest, 1);
    p1 = dest + 1;
    MI_CpuCopy8(&s, p1, sizeof(u16));
    p2 = p1 + sizeof(u16);
    MI_CpuCopy8(&a2, p2, 1);
    p3 = p2 + 1;
    MI_CpuCopy8(&a3, p3, sizeof(u32));
    return (p3 + sizeof(u32)) - dest;
}

int WBTi_WriteResGetBlockDonePacket(unsigned char* dest, unsigned short b, int c, int d)
{
    unsigned char tag = WBT_CMD_RES_GET_BLOCK_DONE;
    short val = b;
    unsigned char *c1, *c2, *c3;
    MI_CpuCopy8(&tag, dest, 1);
    c1 = dest + 1;
    MI_CpuCopy8(&val, c1, sizeof(u16));
    c2 = c1 + sizeof(u16);
    MI_CpuCopy8(&c, c2, 1);
    c3 = c2 + 1;
    MI_CpuCopy8(&d, c3, sizeof(u32));
    return c3 + sizeof(u32) - dest;
}

int WBTi_WriteReqUserDataPacket(
        unsigned char* dest, unsigned short a1, unsigned char a2, const void* a3, unsigned char a4
)
{
    unsigned char hdr = WBT_CMD_REQ_USER_DATA;
    unsigned short s = a1;
    unsigned char *p1, *p2, *p3, *p4;
    MI_CpuCopy8(&hdr, dest, 1);
    p1 = dest + 1;
    MI_CpuCopy8(&s, p1, sizeof(u16));
    p2 = p1 + sizeof(u16);
    MI_CpuCopy8(&a2, p2, 1);
    p3 = p2 + 1;
    MI_CpuCopy8(&a4, p3, 1);
    p4 = p3 + 1;
    MI_CpuCopy8(a3, p4, WBT_SIZE_USER_DATA);
    return (p4 + WBT_SIZE_USER_DATA) - dest;
}

int WBTi_WriteResUserDataPacket(unsigned char* dest, unsigned short v, unsigned char b)
{
    unsigned char tag = WBT_CMD_RES_USER_DATA;
    short val = v;
    unsigned char *c1, *c2;
    MI_CpuCopy8(&tag, dest, 1);
    c1 = dest + 1;
    MI_CpuCopy8(&val, c1, sizeof(u16));
    c2 = c1 + sizeof(u16);
    MI_CpuCopy8(&b, c2, 1);
    return c2 + 1 - dest;
}

int sLastSentSeqNo = -1;
int sLastSentBlockId = -1;
int sPrevSentSeqNo = -1;

int WBTi_ChooseSendSeqNo(unsigned int key, int val)
{
    int num_items;
    WBTBlockInfoList* node;
    int q;

    node = WBTi_GetBlockInfoListHead();
    if (key < WBT_BLOCK_ID_LIST_LIMIT)
        return val;

    while (node != 0) {
        if (node->data_info.id == key) {
            if (key == sLastSentBlockId) {
                num_items = 0;
                while (val == sLastSentSeqNo || val == sPrevSentSeqNo) {
                    val += 1;
                    q = WBTi_GetOwnPacketSize();
                    q = (node->data_info.block_size + q - 1) / WBTi_GetOwnPacketSize();
                    q -= 1;
                    if (val > q)
                        val = 0;
                    num_items += 1;
                    if (num_items > 2)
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

char* WBTi_GetPacketData(unsigned int id, int index)
{
    WBTBlockInfoList* node = WBTi_GetBlockInfoListHead();

    if (id < WBT_BLOCK_ID_LIST_LIMIT) {
        unsigned int i = 0;
        for (;;) {
            if (i == id)
                return (char*)node + index * WBTi_GetOwnPacketSize();
            i++;
            if (node != 0)
                node = node->next;
            else
                return 0;
        }
    }

    while (node != 0) {
        if (node->data_info.id == id) {
            char* base = node->data_ptr;
            return base + index * WBTi_GetOwnPacketSize();
        }
        node = node->next;
    }

    return 0;
}

void WBTi_InitPacketBitmap(WBTPacketBitmap* packet, int length, unsigned int* bitmap, unsigned char* buffer)
{
    int d = WBTi_GetPeerPacketSize();
    int r;
    packet->length = length;
    packet->next = 0;
    packet->current = 0;
    packet->recv_count = 0;
    packet->count = length / d + (length % d != 0);
    packet->bitmap = bitmap;
    packet->buffer = buffer;
    r = WBT_CalcPacketbitmapSize(length);
    MI_CpuClear8(bitmap, r);
}

int WBTi_IsPacketReceived(WBTPacketBitmap* p, int i)
{
    int w = p->bitmap[i >> 5];
    i = 1 << (i & WBT_BITMAP_BIT_MASK);
    return (w & i) != 0;
}

void WBTi_MarkPacketReceived(WBTPacketBitmap* pkt_bmp, int value)
{
    pkt_bmp->recv_count += 1;
    pkt_bmp->current = value;

    pkt_bmp->bitmap[value >> 5] |= 1 << (value & WBT_BITMAP_BIT_MASK);
}

int WBTi_FindMissingPacket(WBTPacketBitmap* pkt_bmp)
{
    int index = pkt_bmp->current + 1;
    int start;
    int bit;
    unsigned int* word;
    if (index >= pkt_bmp->count)
        index = 0;
    word = pkt_bmp->bitmap + (index >> 5);
    start = index;
    bit = index & WBT_BITMAP_BIT_MASK;

    for (;;) {
        if (!(*word & (1 << bit)))
            goto found;
        index++;
        if (index < pkt_bmp->count) {
            bit++;
            if (bit > WBT_BITMAP_BIT_MASK) {
                bit = 0;
                word++;
            }
        } else {
            index = 0;
            bit = 0;
            word = pkt_bmp->bitmap;
        }
        if (index == start)
            goto fail;
    }
found:
    pkt_bmp->next = index;
    return index;
fail:
    return -1;
}

int WBTi_StorePacket(WBTPacketBitmap* pkt_bmp, int index, const void* dest)
{
    int num_items = WBTi_GetPeerPacketSize();
    int cnt_value = pkt_bmp->count;
    unsigned char* base = pkt_bmp->buffer;
    if (index < cnt_value) {
        if (index == cnt_value - 1) {
            int rem = pkt_bmp->length % num_items;
            if (rem != 0)
                MI_CpuCopy8(dest, base + index * num_items, rem);
            else
                MI_CpuCopy8(dest, base + index * num_items, num_items);
        } else {
            MI_CpuCopy8(dest, base + index * num_items, num_items);
        }
    } else {
        return 0;
    }
    return 1;
}

void WBTi_NotifySystemCallback(WBTWork* work, int sel, int index, s16 a3)
{
    WBTPeerRecord* c = &work->peer[index];
    WBTCommand* origin_ptr = &work->system_cmd;

    if (sel != WBT_CMD_PREPARE_SEND_DATA && c->cmd_counter == c->last_cmd_counter)
        return;

    origin_ptr->command = WBT_CMD_SYSTEM_CALLBACK;
    origin_ptr->peer_bmp = (1 << index);
    c->last_cmd_counter = c->cmd_counter;
    origin_ptr->peer_cmd_counter = c->cmd_counter;
    origin_ptr->result = a3;

    switch (sel) {
        case WBT_CMD_REQ_GET_BLOCK_DONE:
            origin_ptr->u.blockdone.block_id = c->block_id;
            break;
        case WBT_CMD_REQ_SYNC:
            origin_ptr->u.sync.num_of_list = c->num_of_list;
            origin_ptr->u.sync.peer_packet_size = c->peer_packet_size;
            origin_ptr->u.sync.my_packet_size = c->my_packet_size;
            break;
        case WBT_CMD_REQ_USER_DATA: {
            u8 v = c->user_data_size;
            if (v > WBT_SIZE_USER_DATA) {
                origin_ptr->u.user_data.size = 0;
                break;
            }
            origin_ptr->u.user_data.size = v;
            MI_CpuCopy8(c->user_data, origin_ptr->u.user_data.data, origin_ptr->u.user_data.size);
        } break;
        case WBT_CMD_SYSTEM_CALLBACK:
        case WBT_CMD_REQ_ERROR:
            break;
    }

    origin_ptr->event = sel;
    {
        WBTCallback fn = origin_ptr->callback;
        if (fn)
            fn(origin_ptr);
    }
}

void WBTi_NotifyCommandResponse(WBTWork* wbt_work, int wbt_result, int r2)
{
    WBTPeerRecord* e = &wbt_work->peer[r2];
    unsigned short bit_mask = 1 << r2;

    wbt_work->cmd.peer_bmp = bit_mask;
    if (wbt_work->cmd.my_cmd_counter != e->cmd_counter)
        return;
    wbt_work->cmd.peer_cmd_counter = e->cmd_counter;
    if ((wbt_work->cmd.target_bmp & bit_mask) != 0) {
        wbt_work->cmd.target_bmp &= ~bit_mask;

        switch (wbt_result) {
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
                wbt_work->cmd.u.sync.num_of_list = e->num_of_list;
                wbt_work->cmd.u.sync.peer_packet_size = e->peer_packet_size;
                wbt_work->cmd.u.sync.my_packet_size = e->my_packet_size;
                break;
        }

        wbt_work->cmd.event = wbt_result;
        if (wbt_work->cmd.callback != 0) {
            wbt_work->cmd.callback(&wbt_work->cmd);
        }
    }
    if (wbt_work->cmd.target_bmp == 0)
        wbt_work->cmd.command = WBT_CMD_REQ_NONE;
}

static inline int is_targeted(u16 aid_bits)
{
    if (WBT_GetOwnAid() == -1) {
        return 0;
    } else if (aid_bits & (1 << WBT_GetOwnAid())) {
        return 1;
    } else {
        return 0;
    }
}

int WBTi_ParsePacket(WBTWork* work, int aid, int buf, int size)
{
    int consumed;
    int field;
    WBTPeerRecord* peer;
    const u8* cur_entry;
    WBTPeerRecv* recv;

    peer = &work->peer[aid];
    field = 1;
    recv = &work->peer[aid].recv;
    consumed = 0;
    cur_entry = (const u8*)buf;
    peer->state = 1;
    if (size == 0) {
        return 0;
    }
    if (size > 0) {
        do {
            switch (field) {
                case 1:
                    MI_CpuCopy8(cur_entry, &peer->command, 1);
                    cur_entry += 1;
                    consumed += 1;
                    field = WBT_FIELD_TARGET_BMP;
                    break;
                case WBT_FIELD_TARGET_BMP:
                    MI_CpuCopy8(cur_entry, &peer->target_bmp, sizeof(u16));
                    cur_entry += sizeof(u16);
                    consumed += sizeof(u16);
                    if (!is_targeted(peer->target_bmp)) {
                        return consumed;
                    }
                    field = WBT_FIELD_COUNTER;
                    break;
                case WBT_FIELD_COUNTER: {
                    u8 cmd;
                    MI_CpuCopy8(cur_entry, &peer->cmd_counter, 1);
                    cmd = peer->command;
                    cur_entry += 1;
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
                    MI_CpuCopy8(cur_entry, &peer->user_data_size, 1);
                    cur_entry += 1;
                    consumed += 1;
                    field = WBT_FIELD_USER_DATA;
                    break;
                case WBT_FIELD_USER_DATA:
                    peer->user_data = cur_entry;
                    WBTi_NotifySystemCallback(work, peer->command, aid, 0);
                    peer->state = WBT_PEER_STATE_COMPLETE;
                    return consumed + WBT_SIZE_USER_DATA;
                case WBT_FIELD_NUM_OF_LIST:
                    MI_CpuCopy8(cur_entry, &peer->num_of_list, sizeof(u16));
                    cur_entry += sizeof(u16);
                    consumed += sizeof(u16);
                    if (peer->command == WBT_CMD_RES_SYNC) {
                        field = WBT_FIELD_PACKET_SIZES;
                    }
                    break;
                case WBT_FIELD_PACKET_SIZES: {
                    u8 cmd;
                    MI_CpuCopy8(cur_entry, &peer->peer_packet_size, sizeof(u16));
                    MI_CpuCopy8(cur_entry + sizeof(u16), &peer->my_packet_size, sizeof(u16));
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
                    MI_CpuCopy8(cur_entry, &peer->block_id, sizeof(u32));
                    cmd = peer->command;
                    cur_entry += sizeof(u32);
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
                            } else if (cur_cmd == WBT_CMD_REQ_GET_BLOCKINFO
                                       && work->cmd.u.get.block_id == peer->block_id) {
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
                    MI_CpuCopy8(cur_entry, &peer->seq_no, sizeof(u32));
                    cmd = peer->command;
                    cur_entry += sizeof(u32);
                    consumed += sizeof(u32);
                    switch (cmd) {
                        case WBT_CMD_REQ_GET_BLOCK:
                        case WBT_CMD_REQ_GET_BLOCKINFO:
                            peer->state = WBT_PEER_STATE_COMPLETE;
                            return consumed;
                        case WBT_CMD_RES_GET_BLOCK:
                        case WBT_CMD_RES_GET_BLOCKINFO: {
                            int cur_cmd;
                            peer->user_data = cur_entry;
                            cur_cmd = work->cmd.command;
                            if ((cur_cmd == WBT_CMD_REQ_GET_BLOCK || cur_cmd == WBT_CMD_REQ_GET_BLOCKINFO)
                                && peer->block_id == work->cmd.u.get.block_id
                                && (work->cmd.target_bmp & (u16)(1 << aid))
                                && WBTi_IsPacketReceived(&recv->pkt_bmp, peer->seq_no) == 0) {
                                if (WBTi_StorePacket(&recv->pkt_bmp, peer->seq_no, peer->user_data) == 1) {
                                    WBTi_MarkPacketReceived(&recv->pkt_bmp, peer->seq_no);
                                } else {
                                    WBTi_NotifySystemCallback(
                                            work, WBT_CMD_RES_ERROR, aid, WBT_RESULT_STORE_FAILED
                                    );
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

int WBTi_TryResSync(WBTWork* work, int aid, void* buf, int size)
{
    WBTPeerRecord* peer;
    unsigned short bit_mask;
    int a, b, c, r;

    r = 0;
    peer = &work->peer[aid];
    bit_mask = (1 << aid);
    if (peer->state == WBT_PEER_STATE_COMPLETE && peer->command == WBT_CMD_REQ_SYNC) {
        a = WBT_NumOfRegisteredBlock();
        b = WBTi_GetOwnPacketSize();
        c = WBTi_GetPeerPacketSize();
        r = WBTi_WriteResSyncPacket(buf, bit_mask, peer->cmd_counter, a, b, c);
        peer->state = 1;
    }
    return r;
}

int WBTi_TryResGetBlockDone(WBTWork* work, int index, void* buf, int size)
{
    WBTPeerRecord* e;
    unsigned short bit;
    int r;
    e = &work->peer[index];
    bit = (unsigned short)(1 << index);
    r = 0;
    if (e->state == WBT_PEER_STATE_COMPLETE) {
        if (e->command == WBT_CMD_REQ_GET_BLOCK_DONE) {
            r = WBTi_WriteResGetBlockDonePacket(buf, bit, e->cmd_counter, e->block_id);
            e->state = 1;
        }
    }
    return r;
}

int WBTi_TryResUserData(WBTWork* work, int aid, void* buf, int size)
{
    WBTPeerRecord* peer = &work->peer[aid];
    unsigned short bit_mask = (1 << aid);
    int ret = 0;
    if (peer->state == WBT_PEER_STATE_COMPLETE && peer->command == WBT_CMD_REQ_USER_DATA) {
        ret = WBTi_WriteResUserDataPacket(buf, bit_mask, peer->cmd_counter);
        peer->state = 1;
    }
    return ret;
}

int WBTi_TryResGetBlock(WBTWork* work, int index, void* buf, int size)
{
    int r6 = 0;
    WBTCommand* sys = &work->system_cmd;
    WBTPeerRecord* e = &work->peer[index];
    if (e->state == WBT_PEER_STATE_COMPLETE) {
        u16 r7;
        if (WBT_GetOwnAid() == 0)
            r7 = WBT_TARGET_BMP_PEERS;
        else
            r7 = 1;
        if (e->command == WBT_CMD_REQ_GET_BLOCK) {
            WBTBlockInfoList* node = WBTi_FindBlockInfo(e->block_id);
            if (node != 0) {
                int v = WBTi_ChooseSendSeqNo(e->block_id, e->seq_no);
                if (node->block_type == WBT_BLOCK_LIST_TYPE_COMMON) {
                    char* data = WBTi_GetPacketData(e->block_id, v);
                    if (data == 0) {
                        r6 = WBTi_WriteResGetBlockPacket(
                                buf, r7, e->cmd_counter, e->block_id, e->seq_no, 0, 0
                        );
                    } else {
                        r6 = WBTi_WriteResGetBlockPacket(
                                buf, r7, e->cmd_counter, e->block_id, v, data, WBTi_GetOwnPacketSize()
                        );
                    }
                } else if (node->block_type == WBT_BLOCK_LIST_TYPE_USER) {
                    sys->u.prepare_send_data.block_id = e->block_id;
                    sys->u.prepare_send_data.block_seq_no = v;
                    sys->u.prepare_send_data.own_packet_size = WBTi_GetOwnPacketSize();
                    sys->u.prepare_send_data.data_ptr = 0;
                    WBTi_NotifySystemCallback(work, WBT_CMD_PREPARE_SEND_DATA, index, 0);
                    if (sys->u.prepare_send_data.data_ptr != 0) {
                        r6 = WBTi_WriteResGetBlockPacket(
                                buf,
                                r7,
                                e->cmd_counter,
                                sys->u.prepare_send_data.block_id,
                                sys->u.prepare_send_data.block_seq_no,
                                sys->u.prepare_send_data.data_ptr,
                                sys->u.prepare_send_data.own_packet_size
                        );
                    }
                }
            }
            e->state = 1;
        }
    }
    return r6;
}

int WBTi_TryResGetBlockInfo(WBTWork* work, int index, void* buf, int size)
{
    WBTPeerRecord* e = &work->peer[index];
    int r7 = 0;
    if (e->state == WBT_PEER_STATE_COMPLETE) {
        u16 r5;
        if (WBT_GetOwnAid() == 0)
            r5 = WBT_TARGET_BMP_ALL;
        else
            r5 = 1;
        if (e->command == WBT_CMD_REQ_GET_BLOCKINFO) {
            int r8 = WBTi_ChooseSendSeqNo(e->block_id, e->seq_no);
            char* data = WBTi_GetPacketData(e->block_id, r8);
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

int WBTi_ContinueCommand(WBTWork* work, void* buf, int size)
{
    int ret = 0;
    int i;

    switch (work->cmd.command) {
        case WBT_CMD_REQ_SYNC:
            ret = WBTi_WriteReqSyncPacket(
                    buf,
                    work->cmd.target_bmp,
                    work->cmd.my_cmd_counter,
                    WBTi_GetOwnPacketSize(),
                    WBTi_GetPeerPacketSize()
            );
            break;
        case WBT_CMD_REQ_GET_BLOCK:
        case WBT_CMD_REQ_GET_BLOCKINFO: {
            WBTPeerRecv* recv = &work->peer[0].recv;
            for (i = 0; i < WBT_MAX_PEERS; i++, recv = (WBTPeerRecv*)((char*)recv + sizeof(WBTPeerRecord))) {
                int bit = 1 << i;
                if (work->cmd.target_bmp & (u16)bit) {
                    int v = WBTi_FindMissingPacket(&recv->pkt_bmp);
                    if (v == -1) {
                        ret = WBTi_WriteReqGetBlockDonePacket(
                                buf, bit, work->cmd.my_cmd_counter, work->cmd.u.get.block_id
                        );
                    } else {
                        u16 bit_mask = work->cmd.target_bmp;
                        if (work->cmd.command == WBT_CMD_REQ_GET_BLOCK)
                            ret = WBTi_WriteReqGetBlockPacket(
                                    buf, bit_mask, work->cmd.my_cmd_counter, work->cmd.u.get.block_id, v
                            );
                        else
                            ret = WBTi_WriteReqGetBlockInfoPacket(
                                    buf, bit_mask, work->cmd.my_cmd_counter, work->cmd.u.get.block_id, v
                            );
                    }
                    if (ret != 0)
                        return ret;
                }
            }
            break;
        }
        case WBT_CMD_REQ_USER_DATA:
            ret = WBTi_WriteReqUserDataPacket(
                    buf,
                    work->cmd.target_bmp,
                    work->cmd.my_cmd_counter,
                    work->cmd.u.user_data.data,
                    work->cmd.u.user_data.size
            );
            break;
    }
    return ret;
}

int WBTi_StartQueuedCommand(WBTWork* work, void* buf, int size)
{
    int t;
    int ret = 0;
    WBTCommand* st = (WBTCommand*)((long long)(unsigned int)&work->queued_cmd);
    int b;
    int i;
    WBTPeerRecv* recv;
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
            for (i = 0; i < WBT_MAX_PEERS; i++, recv = (WBTPeerRecv*)((char*)recv + sizeof(WBTPeerRecord))) {
                if ((work->cmd.target_bmp >> i) & 1)
                    WBTi_InitPacketBitmap(
                            &recv->pkt_bmp,
                            work->cmd.u.get.recv_data_size,
                            recv->blockinfo_bits,
                            work->cmd.u.get.recv_buf_table[i]
                    );
            }
            if (((WBTCommand*)((unsigned int)&work->queued_cmd))->command == WBT_CMD_REQ_GET_BLOCK)
                ret = WBTi_WriteReqGetBlockPacket(
                        buf, work->cmd.target_bmp, work->cmd.my_cmd_counter, work->cmd.u.get.block_id, 0
                );
            else
                ret = WBTi_WriteReqGetBlockInfoPacket(
                        buf, work->cmd.target_bmp, work->cmd.my_cmd_counter, work->cmd.u.get.block_id, 0
                );
            break;
        case WBT_CMD_REQ_GET_BLOCK:
            MI_CpuCopy32(st, &work->cmd, sizeof(WBTCommand));
            work->cmd.my_cmd_counter = t;
            recv = &work->peer[0].recv;
            for (i = 0; i < WBT_MAX_PEERS; i++, recv = (WBTPeerRecv*)((char*)recv + sizeof(WBTPeerRecord))) {
                if ((work->cmd.target_bmp >> i) & 1)
                    WBTi_InitPacketBitmap(
                            &recv->pkt_bmp,
                            work->cmd.u.get.recv_data_size,
                            work->cmd.u.get.pkt_bmp_table[i],
                            work->cmd.u.get.recv_buf_table[i]
                    );
            }
            if (((WBTCommand*)((unsigned int)&work->queued_cmd))->command == WBT_CMD_REQ_GET_BLOCK)
                ret = WBTi_WriteReqGetBlockPacket(
                        buf, work->cmd.target_bmp, work->cmd.my_cmd_counter, work->cmd.u.get.block_id, 0
                );
            else
                ret = WBTi_WriteReqGetBlockInfoPacket(
                        buf, work->cmd.target_bmp, work->cmd.my_cmd_counter, work->cmd.u.get.block_id, 0
                );
            break;
        case WBT_CMD_REQ_USER_DATA:
            MI_CpuCopy32(st, &work->cmd, sizeof(WBTCommand));
            work->cmd.my_cmd_counter = t;
            ret = WBTi_WriteReqUserDataPacket(
                    buf,
                    work->cmd.target_bmp,
                    work->cmd.my_cmd_counter,
                    work->cmd.u.user_data.data,
                    work->cmd.u.user_data.size
            );
            break;
    }
    ((WBTCommand*)((unsigned int)&work->queued_cmd))->command = WBT_CMD_REQ_NONE;
    return ret;
}
