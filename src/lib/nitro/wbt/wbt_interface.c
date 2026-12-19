#include "base_types.h"
#include "nitro/os/os_cpu_mode.h"
#include "nitro/mi/mi_memory_ops.h"
#include "nitro/wbt/wbt_interface.h"
#include "nitro/wbt/wbt_internal.h"

typedef struct {
    int initialized;
    u8 rest[0xf5c];
} wbt_bss_blob;

extern wbt_bss_blob sWbtBssTail;
extern u8 sCommandCounter;
extern s16 sPeerPacketSize;
extern s16 sOwnPacketSize;
extern WBTBlockInfoList* sBlockInfoList;
extern WBTWork sWbtWork;
extern WBTCommand sQueuedCommand;

void WBTi_ParsePacket(WBTWork* work_area, int a, int b, int c);
int WBTi_WriteReqWaitPacket(void* dst, unsigned short b, char c);

WBTBlockInfoList* WBTi_FindBlockInfo(int key);
void WBTi_SetBlockInfoListHead(WBTBlockInfoList* list);
WBTBlockInfoList* WBTi_GetBlockInfoListHead(void);
int WBTi_QueueCommand(WBTCommand* thiz);
WBTCommand* WBTi_GetQueuedCommand(void);
WBTWork* WBTi_GetWork(void);
void WBTi_SetOwnPacketSize(int v);
void WBTi_SetPeerPacketSize(int v);
int WBTi_GetOwnPacketSize(void);
int WBTi_GetPeerPacketSize(void);
void WBTi_ResetCommandCounter(void);
void WBTi_NextCommandCounter(void);
int WBTi_GetCommandCounter(void);

int WBTi_GetCommandCounter(void)
{
    return sCommandCounter;
}

void WBTi_NextCommandCounter(void)
{
    sCommandCounter++;
    if (sCommandCounter == 0) {
        sCommandCounter++;
    }
}

void WBTi_ResetCommandCounter(void)
{
    sCommandCounter = 0;
}

int WBTi_GetPeerPacketSize(void)
{
    return sPeerPacketSize;
}

int WBTi_GetOwnPacketSize(void)
{
    return sOwnPacketSize;
}

void WBTi_SetPeerPacketSize(int v)
{
    sPeerPacketSize = v;
}

void WBTi_SetOwnPacketSize(int v)
{
    sOwnPacketSize = v;
}

WBTWork* WBTi_GetWork(void)
{
    return &sWbtWork;
}

WBTCommand* WBTi_GetQueuedCommand(void)
{
    return &sQueuedCommand;
}

int WBTi_QueueCommand(WBTCommand* thiz)
{
    OSIntrMode saved = OS_DisableInterrupts();
    WBTCommand* r;
    if (sWbtBssTail.initialized != 1) {
        OS_RestoreInterrupts(saved);
        return 0;
    }
    r = WBTi_GetQueuedCommand();
    if (r == 0 || r->command != WBT_CMD_REQ_NONE) {
        OS_RestoreInterrupts(saved);
        return 0;
    }
    MI_CpuCopy32(thiz, &sQueuedCommand, WBT_COMMAND_SIZE);
    OS_RestoreInterrupts(saved);
    return 1;
}

WBTBlockInfoList* WBTi_GetBlockInfoListHead(void)
{
    return sBlockInfoList;
}

void WBTi_SetBlockInfoListHead(WBTBlockInfoList* list)
{
    sBlockInfoList = list;
}

WBTBlockInfoList* WBTi_FindBlockInfo(int key)
{
    WBTBlockInfoList* cursor = WBTi_GetBlockInfoListHead();
    while (cursor != 0) {
        if (cursor->data_info.id == key)
            return cursor;
        cursor = cursor->next;
    }
    return 0;
}

int sOwnAid = -1;

void WBT_SetOwnAid(int aid)
{
    sOwnAid = aid;
}

int WBT_GetOwnAid(void)
{
    return sOwnAid;
}

int WBT_AidbitmapToAid(u16 aid_bmp)
{
    int i;
    for (i = 0; i < WBT_MAX_PEERS; i++)
        if ((aid_bmp >> i) & 1)
            return i;
    return -1;
}

int WBT_CalcPacketbitmapSize(int a)
{
    int d = WBTi_GetPeerPacketSize();
    int n = (a % d != 0 ? 1 : 0) + a / d;
    int r = (n & WBT_BITMAP_BIT_MASK ? 1 : 0) + (n >> 5);
    return r << 2;
}

int WBT_SetPacketSize(int a, int b)
{
    int x = WBTi_GetWork()->cmd.command;
    if (x == WBT_CMD_REQ_GET_BLOCK || x == WBT_CMD_REQ_GET_BLOCKINFO)
        return 0;
    WBTi_SetOwnPacketSize(a - WBT_PACKET_OVERHEAD);
    WBTi_SetPeerPacketSize(b - WBT_PACKET_OVERHEAD);
    return 1;
}

int WBT_NumOfRegisteredBlock(void)
{
    int n = 0;
    WBTBlockInfoList* cursor = WBTi_GetBlockInfoListHead();
    if (cursor != 0) {
        do {
            cursor = cursor->next;
            n++;
        } while (cursor != 0);
    }
    return n;
}

int WBT_RegisterBlock(
        WBTBlockInfoList* block_info_list,
        u32 block_id,
        const void* user_id,
        const void* data_ptr,
        int data_size,
        u16 permission_bmp
)
{
    OSIntrMode saved_irq = OS_DisableInterrupts();
    if (WBTi_GetBlockInfoListHead() == 0) {
        WBTi_SetBlockInfoListHead(block_info_list);
    } else {
        WBTBlockInfoList* cursor = WBTi_GetBlockInfoListHead();
        WBTBlockInfoList* nx = cursor->next;
        if (nx != 0) {
            do {
                cursor = nx;
                nx = nx->next;
            } while (nx != 0);
        }
        cursor->next = block_info_list;
    }
    if (data_ptr == 0) {
        block_info_list->block_type = WBT_BLOCK_LIST_TYPE_USER;
    } else {
        block_info_list->data_ptr = (void*)data_ptr;
        block_info_list->block_type = WBT_BLOCK_LIST_TYPE_COMMON;
    }
    block_info_list->next = 0;
    block_info_list->data_info.id = block_id;
    block_info_list->data_info.block_size = data_size;
    block_info_list->permission_bmp = permission_bmp;
    MI_CpuCopy8(user_id, block_info_list->data_info.user_id, WBT_USER_ID_LEN);
    OS_RestoreInterrupts(saved_irq);
    return 1;
}

WBTBlockInfoList* WBT_UnregisterBlock(u32 block_id)
{
    OSIntrMode saved = (0, OS_DisableInterrupts());
    WBTBlockInfoList* first = WBTi_GetBlockInfoListHead();
    WBTBlockInfoList* current;
    WBTBlockInfoList* previous;
    if (first == 0) {
        OS_RestoreInterrupts(saved);
        return 0;
    }
    if (first->data_info.id == block_id) {
        WBTi_SetBlockInfoListHead(first->next);
        OS_RestoreInterrupts(saved);
        return first;
    }
    previous = first;
    current = previous->next;
    while (current != 0) {
        if (current->data_info.id == block_id) {
            previous->next = current->next;
            OS_RestoreInterrupts(saved);
            return current;
        }
        previous = current;
        current = current->next;
    }

    OS_RestoreInterrupts(saved);
    return 0;
}

void WBT_RequestSync(u16 target_bmp, WBTCallback callback)
{
    WBTCommand cmd;
    cmd.command = WBT_CMD_REQ_SYNC;
    cmd.target_bmp = target_bmp;
    cmd.callback = callback;
    WBTi_QueueCommand(&cmd);
}

void WBT_GetBlockInfo(u16 target_bmp, int index, const void* recv_buf_table, WBTCallback callback)
{
    WBTCommand cmd;
    cmd.command = WBT_CMD_REQ_GET_BLOCKINFO;
    cmd.target_bmp = target_bmp;
    cmd.callback = callback;
    cmd.u.get.block_id = index;
    cmd.u.get.recv_data_size = sizeof(WBTBlockInfo);
    MI_CpuCopy32(recv_buf_table, cmd.u.get.recv_buf_table, sizeof(cmd.u.get.recv_buf_table));
    WBTi_QueueCommand(&cmd);
}

void WBT_GetBlock(
        u16 target_bmp,
        u32 block_id,
        const void* recv_buf_table,
        u32 recv_size,
        const void* pkt_bmp_table,
        WBTCallback callback
)
{
    WBTCommand cmd;
    cmd.command = WBT_CMD_REQ_GET_BLOCK;
    cmd.target_bmp = target_bmp;
    cmd.callback = callback;
    cmd.u.get.block_id = block_id;
    cmd.u.get.recv_data_size = recv_size;
    MI_CpuCopy32(recv_buf_table, cmd.u.get.recv_buf_table, sizeof(cmd.u.get.recv_buf_table));
    MI_CpuCopy32(pkt_bmp_table, cmd.u.get.pkt_bmp_table, sizeof(cmd.u.get.pkt_bmp_table));
    WBTi_QueueCommand(&cmd);
}

int WBT_PutUserData(u16 target_bmp, const void* data, s32 size, WBTCallback callback)
{
    WBTCommand cmd;
    if (size < 0 || size > WBT_SIZE_USER_DATA)
        return 0;
    cmd.target_bmp = target_bmp;
    cmd.command = WBT_CMD_REQ_USER_DATA;
    cmd.callback = callback;
    MI_CpuCopy8(data, cmd.u.user_data.data, size);
    cmd.u.user_data.size = (u8)size;
    return WBTi_QueueCommand(&cmd);
}

int sLastServedAid = 1;

int WBTi_MakeParentSendPacket(void* buf, int size)
{
    int r;
    int i;
    WBTWork* work_area = WBTi_GetWork();

    for (i = 1; i < WBT_MAX_PEERS; i++) {
        r = WBTi_TryResUserData(work_area, i, buf, size);
        if (r)
            return r;
    }

    for (i = 1; i < WBT_MAX_PEERS; i++) {
        r = WBTi_TryResSync(work_area, i, buf, size);
        if (r)
            return r;
    }

    for (i = 1; i < WBT_MAX_PEERS; i++) {
        r = WBTi_TryResGetBlockInfo(work_area, i, buf, size);
        if (r)
            return r;
    }

    for (i = 1; i < WBT_MAX_PEERS; i++) {
        r = WBTi_TryResGetBlockDone(work_area, i, buf, size);
        if (r)
            return r;
    }

    r = WBTi_ContinueCommand(work_area, buf, size);
    if (r)
        return r;

    r = WBTi_StartQueuedCommand(work_area, buf, size);
    if (r)
        return r;

    i = sLastServedAid;
    do {
        i = i + 1;
        if (i > WBT_MAX_PEERS - 1) {
            i = 1;
        }
        r = WBTi_TryResGetBlock(work_area, i, buf, size);
        if (r) {
            sLastServedAid = i;
            return r;
        }
    } while (i != sLastServedAid);

    return WBTi_WriteReqWaitPacket(buf, WBT_TARGET_BMP_PEERS, 0);
}

void WBTi_ParentRecvPacket(int a, int b, int c)
{
    if (c <= 0)
        return;
    WBTi_ParsePacket(WBTi_GetWork(), a, b, c);
}

void WBTi_ChildRecvPacket(int a, int b)
{
    WBTi_ParsePacket(WBTi_GetWork(), 0, a, b);
}

int WBTi_MakeChildSendPacket(void* buf, int size)
{
    int r;
    WBTWork* work_area = WBTi_GetWork();
    r = WBTi_TryResUserData(work_area, 0, buf, size);
    if (r)
        return r;
    r = WBTi_TryResSync(work_area, 0, buf, size);
    if (r)
        return r;
    r = WBTi_TryResGetBlockInfo(work_area, 0, buf, size);
    if (r)
        return r;
    r = WBTi_TryResGetBlockDone(work_area, 0, buf, size);
    if (r)
        return r;
    r = WBTi_TryResGetBlock(work_area, 0, buf, size);
    if (r)
        return r;
    r = WBTi_ContinueCommand(work_area, buf, size);
    if (r)
        return r;
    r = WBTi_StartQueuedCommand(work_area, buf, size);
    if (r)
        return r;
    return WBTi_WriteReqWaitPacket(buf, WBT_TARGET_BMP_ALL, 0);
}

void WBT_InitParent(int send_packet_size, int recv_packet_size, WBTCallback callback)
{
    OSIntrMode saved = OS_DisableInterrupts();
    int i;
    WBTWork* work_area;
    WBTCommand cmd;

    if (sWbtBssTail.initialized == 1) {
        OS_RestoreInterrupts(saved);
        return;
    }
    sWbtBssTail.initialized = 1;
    WBT_SetOwnAid(0);
    WBTi_SetBlockInfoListHead(0);
    work_area = WBTi_GetWork();
    work_area->cmd.command = WBT_CMD_REQ_NONE;
    work_area->cmd.target_bmp = 0;
    work_area->cmd.peer_bmp = 0;
    work_area->cmd.callback = 0;
    work_area->system_cmd.command = WBT_CMD_REQ_NONE;
    work_area->system_cmd.target_bmp = 0;
    work_area->system_cmd.peer_bmp = 0;
    work_area->system_cmd.callback = callback;
    i = 0;
    do {
        work_area->peer[i].last_cmd_counter = 0;
        i++;
    } while (i < WBT_MAX_PEERS);
    cmd.command = WBT_CMD_REQ_NONE;
    WBTi_QueueCommand(&cmd);
    WBTi_ResetCommandCounter();
    WBTi_SetOwnPacketSize(send_packet_size - WBT_PACKET_OVERHEAD);
    WBTi_SetPeerPacketSize(recv_packet_size - WBT_PACKET_OVERHEAD);
    OS_RestoreInterrupts(saved);
}

void WBT_InitChild(WBTCallback callback)
{
    OSIntrMode saved = OS_DisableInterrupts();
    int i;
    WBTWork* work_area;
    WBTCommand cmd;

    if (sWbtBssTail.initialized == 1) {
        OS_RestoreInterrupts(saved);
        return;
    }
    sWbtBssTail.initialized = 1;
    WBT_SetOwnAid(-1);
    WBTi_SetBlockInfoListHead(0);
    work_area = WBTi_GetWork();
    work_area->cmd.command = WBT_CMD_REQ_NONE;
    work_area->cmd.target_bmp = 0;
    work_area->cmd.peer_bmp = 0;
    work_area->cmd.callback = 0;
    work_area->system_cmd.command = WBT_CMD_REQ_NONE;
    work_area->system_cmd.target_bmp = 0;
    work_area->system_cmd.peer_bmp = 0;
    work_area->system_cmd.callback = callback;
    for (i = 0; i < WBT_MAX_PEERS; i++) {
        work_area->peer[i].last_cmd_counter = 0;
    }
    cmd.command = WBT_CMD_REQ_NONE;
    WBTi_QueueCommand(&cmd);
    WBTi_ResetCommandCounter();
    WBTi_SetOwnPacketSize(0);
    WBTi_SetPeerPacketSize(0);
    OS_RestoreInterrupts(saved);
}

void WBT_End(void)
{
    OSIntrMode saved = OS_DisableInterrupts();
    WBTWork* work_area;
    int i;
    WBTCommand cmd;
    if (sWbtBssTail.initialized == 0) {
        OS_RestoreInterrupts(saved);
        return;
    }
    sWbtBssTail.initialized = 0;
    WBT_SetOwnAid(-1);
    WBTi_SetBlockInfoListHead(0);
    work_area = WBTi_GetWork();
    work_area->cmd.command = WBT_CMD_REQ_NONE;
    work_area->cmd.target_bmp = 0;
    work_area->cmd.peer_bmp = 0;
    work_area->cmd.callback = 0;
    work_area->system_cmd.command = WBT_CMD_REQ_NONE;
    work_area->system_cmd.target_bmp = 0;
    work_area->system_cmd.peer_bmp = 0;
    work_area->system_cmd.callback = 0;
    for (i = 0; i < WBT_MAX_PEERS; i++) {
        work_area->peer[i].last_cmd_counter = 0;
    }
    cmd.command = WBT_CMD_REQ_NONE;
    WBTi_QueueCommand(&cmd);
    WBTi_ResetCommandCounter();
    WBTi_SetOwnPacketSize(-1);
    WBTi_SetPeerPacketSize(-1);
    OS_RestoreInterrupts(saved);
}

wbt_bss_blob sWbtBssTail;

int WBT_MpParentSendHook(void* sendbuf, int send_size)
{
    unsigned short r = 0;
    if (send_size > 0 && sendbuf != 0) {
        r = WBTi_MakeParentSendPacket(sendbuf, send_size);
    }
    return r;
}

void WBT_MpParentRecvHook(int a, int b, int c)
{
    if (a == 0)
        return;
    if (b == 0)
        return;
    if (b == WBT_TARGET_BMP_ALL)
        return;
    WBTi_ParentRecvPacket(c, a, b);
}

int WBT_MpChildSendHook(void* sendbuf, int send_size)
{
    if (send_size > 0 && sendbuf != 0)
        return WBTi_MakeChildSendPacket(sendbuf, send_size);
}

void WBT_MpChildRecvHook(int a, int b)
{
    if (a == 0)
        return;
    if (b == 0)
        return;
    if (b == WBT_TARGET_BMP_ALL)
        return;
    WBTi_ChildRecvPacket(a, b);
}
