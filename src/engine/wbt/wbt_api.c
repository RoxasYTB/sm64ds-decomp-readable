/* NitroSDK wbt_api.c: the public wireless-block-transfer API and the
 * library-instance state behind it. The protocol machine and packet writers
 * are in wbt_context.c. */
#include "types.h"
#include "nitro/os/system.h"
#include "nitro/mi/memory.h"
#include "nitro/wbt.h"
#include "private/arm9_wbt.h"

/* sWbtBssTail is the terminal ARM9 .bss blob below; these labels are
 * interior views of it which the linker script also exposes to other TUs. */
typedef struct {
    int initialized;
    u8 rest[0xf5c];
} WbtBssBlob;

extern WbtBssBlob sWbtBssTail;
extern u8 sCommandCounter;
extern s16 sPeerPacketSize;
extern s16 sOwnPacketSize;
extern WBTBlockInfoList *sBlockInfoList;
extern WBTWork sWbtWork;
extern WBTCommand sQueuedCommand;

void WBTi_ParsePacket(WBTWork *work, int a, int b, int c);
int WBTi_WriteReqWaitPacket(void *dst, unsigned short b, char c);

WBTBlockInfoList *WBTi_FindBlockInfo(int key);
void WBTi_SetBlockInfoListHead(WBTBlockInfoList *list);
WBTBlockInfoList *WBTi_GetBlockInfoListHead(void);
int WBTi_QueueCommand(WBTCommand *thiz);
WBTCommand *WBTi_GetQueuedCommand(void);
WBTWork *WBTi_GetWork(void);
void WBTi_SetOwnPacketSize(int v);
void WBTi_SetPeerPacketSize(int v);
int WBTi_GetOwnPacketSize(void);
int WBTi_GetPeerPacketSize(void);
void WBTi_ResetCommandCounter(void);
void WBTi_NextCommandCounter(void);
int WBTi_GetCommandCounter(void);

/* The counter the next started command takes. */
int WBTi_GetCommandCounter(void) {
    return sCommandCounter;
}

/* Step the command counter, skipping 0. */
void WBTi_NextCommandCounter(void) {
    sCommandCounter++;
    if (sCommandCounter == 0) {
        sCommandCounter++;
    }
}

/* Reset the command counter. */
void WBTi_ResetCommandCounter(void) {
    sCommandCounter = 0;
}

/* Receive payload size per packet (WBT_SetPacketSize's recv size less the header). */
int WBTi_GetPeerPacketSize(void) {
    return sPeerPacketSize;
}

/* Send payload size per packet (WBT_SetPacketSize's send size less the header). */
int WBTi_GetOwnPacketSize(void) {
    return sOwnPacketSize;
}

/* Set the receive payload size per packet. */
void WBTi_SetPeerPacketSize(int v) {
    sPeerPacketSize = v;
}

/* Set the send payload size per packet. */
void WBTi_SetOwnPacketSize(int v) {
    sOwnPacketSize = v;
}

/* The library's WBTWork. */
WBTWork *WBTi_GetWork(void) {
    return &sWbtWork;
}

/* The queued command slot. */
WBTCommand *WBTi_GetQueuedCommand(void) {
    return &sQueuedCommand;
}

/* Copy a command into the queued slot; 0 if WBT is not initialized or the slot is taken. */
int WBTi_QueueCommand(WBTCommand *thiz) {
    OSIntrMode saved = OS_DisableInterrupts();
    WBTCommand *r;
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

/* Head of the registered-block list. */
WBTBlockInfoList *WBTi_GetBlockInfoListHead(void) {
    return sBlockInfoList;
}

/* Set the head of the registered-block list. */
void WBTi_SetBlockInfoListHead(WBTBlockInfoList *list) {
    sBlockInfoList = list;
}

/* The registered block with this id, or 0. */
WBTBlockInfoList *WBTi_FindBlockInfo(int key) {
    WBTBlockInfoList *p = WBTi_GetBlockInfoListHead();
    while (p != 0) {
        if (p->data_info.id == key)
            return p;
        p = p->next;
    }
    return 0;
}

int sOwnAid = -1;

/* NitroSDK WBT_SetOwnAid and WBT_GetOwnAid: this console's aid, 0 on the
 * parent (WBT_InitParent), -1 before a child has one (WBT_InitChild,
 * WBT_End). */
void WBT_SetOwnAid(int aid) {
    sOwnAid = aid;
}

int WBT_GetOwnAid(void) {
    return sOwnAid;
}

int WBT_AidbitmapToAid(u16 aid_bmp) {
    int i;
    for (i = 0; i < WBT_MAX_PEERS; i++)
        if ((aid_bmp >> i) & 1)
            return i;
    return -1;
}

int WBT_CalcPacketbitmapSize(int a) {
    int d = WBTi_GetPeerPacketSize();
    int n = (a % d != 0 ? 1 : 0) + a / d;
    int r = (n & WBT_BITMAP_BIT_MASK ? 1 : 0) + (n >> 5);
    return r << 2;
}

int WBT_SetPacketSize(int a, int b) {
    int x = WBTi_GetWork()->cmd.command;
    if (x == WBT_CMD_REQ_GET_BLOCK || x == WBT_CMD_REQ_GET_BLOCKINFO)
        return 0;
    WBTi_SetOwnPacketSize(a - WBT_PACKET_OVERHEAD);
    WBTi_SetPeerPacketSize(b - WBT_PACKET_OVERHEAD);
    return 1;
}

int WBT_NumOfRegisteredBlock(void) {
    int n = 0;
    WBTBlockInfoList *p = WBTi_GetBlockInfoListHead();
    if (p != 0) {
        do {
            p = p->next;
            n++;
        } while (p != 0);
    }
    return n;
}

int WBT_RegisterBlock(WBTBlockInfoList *block_info_list, u32 block_id, const void *user_id,
                      const void *data_ptr, int data_size, u16 permission_bmp) {
    OSIntrMode irq = OS_DisableInterrupts();
    if (WBTi_GetBlockInfoListHead() == 0) {
        WBTi_SetBlockInfoListHead(block_info_list);
    } else {
        WBTBlockInfoList *p = WBTi_GetBlockInfoListHead();
        WBTBlockInfoList *nx = p->next;
        if (nx != 0) {
            do {
                p = nx;
                nx = nx->next;
            } while (nx != 0);
        }
        p->next = block_info_list;
    }
    if (data_ptr == 0) {
        block_info_list->block_type = WBT_BLOCK_LIST_TYPE_USER;
    } else {
        block_info_list->data_ptr = (void *)data_ptr;
        block_info_list->block_type = WBT_BLOCK_LIST_TYPE_COMMON;
    }
    block_info_list->next = 0;
    block_info_list->data_info.id = block_id;
    block_info_list->data_info.block_size = data_size;
    block_info_list->permission_bmp = permission_bmp;
    MI_CpuCopy8(user_id, block_info_list->data_info.user_id, WBT_USER_ID_LEN);
    OS_RestoreInterrupts(irq);
    return 1;
}

WBTBlockInfoList *WBT_UnregisterBlock(u32 block_id) {
    OSIntrMode saved = (0, OS_DisableInterrupts());
    WBTBlockInfoList *head = WBTi_GetBlockInfoListHead();
    WBTBlockInfoList *cur;
    WBTBlockInfoList *prev;
    if (head == 0) {
        OS_RestoreInterrupts(saved);
        return 0;
    }
    if (head->data_info.id == block_id) {
        WBTi_SetBlockInfoListHead(head->next);
        OS_RestoreInterrupts(saved);
        return head;
    }
    prev = head;
    cur = prev->next;
    while (cur != 0) {
        if (cur->data_info.id == block_id) {
            prev->next = cur->next;
            OS_RestoreInterrupts(saved);
            return cur;
        }
        prev = cur;
        cur = cur->next;
    }

    OS_RestoreInterrupts(saved);
    return 0;
}

/* NitroSDK WBT_RequestSync: queue a REQ_SYNC command to the peers in
 * target_bmp. */
void WBT_RequestSync(u16 target_bmp, WBTCallback callback) {
    WBTCommand cmd;
    cmd.command = WBT_CMD_REQ_SYNC;
    cmd.target_bmp = target_bmp;
    cmd.callback = callback;
    WBTi_QueueCommand(&cmd);
}

/* NitroSDK WBT_GetBlockInfo: WBT_GetBlock's REQ_GET_BLOCK built as
 * REQ_GET_BLOCKINFO. Entry index of the peers' block list is fetched
 * into the per-aid buffers in recv_buf_table, each one WBTBlockInfo
 * (recv_data_size); only the receive-buffer table is filled. */
void WBT_GetBlockInfo(u16 target_bmp, int index, const void *recv_buf_table, WBTCallback callback) {
    WBTCommand cmd;
    cmd.command = WBT_CMD_REQ_GET_BLOCKINFO;
    cmd.target_bmp = target_bmp;
    cmd.callback = callback;
    cmd.u.get.block_id = index;
    cmd.u.get.recv_data_size = sizeof(WBTBlockInfo);
    MI_CpuCopy32(recv_buf_table, cmd.u.get.recv_buf_table, sizeof(cmd.u.get.recv_buf_table));
    WBTi_QueueCommand(&cmd);
}

/* NitroSDK WBT_GetBlock: queue a REQ_GET_BLOCK command asking the peers
 * in target_bmp for block block_id, recv_size bytes, into the per-aid
 * receive buffers and packet bitmaps of the two 16-entry tables. */
void WBT_GetBlock(u16 target_bmp, u32 block_id, const void *recv_buf_table, u32 recv_size,
                  const void *pkt_bmp_table, WBTCallback callback) {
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

/* NitroSDK WBT_PutUserData: queue a REQ_USER_DATA command that sends the
 * size bytes at data, at most WBT_SIZE_USER_DATA, to the peers in
 * target_bmp. */
int WBT_PutUserData(u16 target_bmp, const void *data, s32 size, WBTCallback callback) {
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

/* Parent's packet for one MP send: replies to each child in aid order, the
 * running and queued commands, then a round-robin block packet; else WAIT. */
int WBTi_MakeParentSendPacket(void *buf, int size) {
    int r;
    int i;
    WBTWork *work = WBTi_GetWork();

    for (i = 1; i < WBT_MAX_PEERS; i++) {
        r = WBTi_TryResUserData(work, i, buf, size);
        if (r)
            return r;
    }

    for (i = 1; i < WBT_MAX_PEERS; i++) {
        r = WBTi_TryResSync(work, i, buf, size);
        if (r)
            return r;
    }

    for (i = 1; i < WBT_MAX_PEERS; i++) {
        r = WBTi_TryResGetBlockInfo(work, i, buf, size);
        if (r)
            return r;
    }

    for (i = 1; i < WBT_MAX_PEERS; i++) {
        r = WBTi_TryResGetBlockDone(work, i, buf, size);
        if (r)
            return r;
    }

    r = WBTi_ContinueCommand(work, buf, size);
    if (r)
        return r;

    r = WBTi_StartQueuedCommand(work, buf, size);
    if (r)
        return r;

    i = sLastServedAid;
    do {
        i = i + 1;
        if (i > WBT_MAX_PEERS - 1) {
            i = 1;
        }
        r = WBTi_TryResGetBlock(work, i, buf, size);
        if (r) {
            sLastServedAid = i;
            return r;
        }
    } while (i != sLastServedAid);

    return WBTi_WriteReqWaitPacket(buf, WBT_TARGET_BMP_PEERS, 0);
}

/* Parse a child's packet (aid, buffer, size). */
void WBTi_ParentRecvPacket(int a, int b, int c) {
    if (c <= 0)
        return;
    WBTi_ParsePacket(WBTi_GetWork(), a, b, c);
}

/* Parse the parent's packet (aid 0). */
void WBTi_ChildRecvPacket(int a, int b) {
    WBTi_ParsePacket(WBTi_GetWork(), 0, a, b);
}

/* Child's packet for one MP send: replies to the parent, the running and
 * queued commands; else WAIT. */
int WBTi_MakeChildSendPacket(void *buf, int size) {
    int r;
    WBTWork *work = WBTi_GetWork();
    r = WBTi_TryResUserData(work, 0, buf, size);
    if (r)
        return r;
    r = WBTi_TryResSync(work, 0, buf, size);
    if (r)
        return r;
    r = WBTi_TryResGetBlockInfo(work, 0, buf, size);
    if (r)
        return r;
    r = WBTi_TryResGetBlockDone(work, 0, buf, size);
    if (r)
        return r;
    r = WBTi_TryResGetBlock(work, 0, buf, size);
    if (r)
        return r;
    r = WBTi_ContinueCommand(work, buf, size);
    if (r)
        return r;
    r = WBTi_StartQueuedCommand(work, buf, size);
    if (r)
        return r;
    return WBTi_WriteReqWaitPacket(buf, WBT_TARGET_BMP_ALL, 0);
}

/* NitroSDK WBT_InitParent(send_packet_size, recv_packet_size, callback): once
 * (sWbtBssTail), store 0 through WBT_SetOwnAid (a child stores -1), reset
 * the running and system commands of the WBTWork that WBTi_GetWork returns,
 * make callback the system command's callback, forget each peer's last
 * command counter, queue an empty command (WBTi_QueueCommand copies its 0x9c
 * bytes into queued_cmd), and set the two packet sizes less the 0xe-byte
 * header (WBTi_SetOwnPacketSize, WBTi_SetPeerPacketSize). WFS_Init passes the file-share
 * packet sizes and WFSi_OnParentSystemCallback, the file-share parent's callback. */
void WBT_InitParent(int send_packet_size, int recv_packet_size, WBTCallback callback) {
    OSIntrMode saved = OS_DisableInterrupts();
    int i;
    WBTWork *work;
    WBTCommand cmd;

    if (sWbtBssTail.initialized == 1) {
        OS_RestoreInterrupts(saved);
        return;
    }
    sWbtBssTail.initialized = 1;
    WBT_SetOwnAid(0);
    WBTi_SetBlockInfoListHead(0);
    work = WBTi_GetWork();
    work->cmd.command = WBT_CMD_REQ_NONE;
    work->cmd.target_bmp = 0;
    work->cmd.peer_bmp = 0;
    work->cmd.callback = 0;
    work->system_cmd.command = WBT_CMD_REQ_NONE;
    work->system_cmd.target_bmp = 0;
    work->system_cmd.peer_bmp = 0;
    work->system_cmd.callback = callback;
    i = 0;
    do {
        work->peer[i].last_cmd_counter = 0;
        i++;
    } while (i < WBT_MAX_PEERS);
    cmd.command = WBT_CMD_REQ_NONE;
    WBTi_QueueCommand(&cmd);
    WBTi_ResetCommandCounter();
    WBTi_SetOwnPacketSize(send_packet_size - WBT_PACKET_OVERHEAD);
    WBTi_SetPeerPacketSize(recv_packet_size - WBT_PACKET_OVERHEAD);
    OS_RestoreInterrupts(saved);
}

/* NitroSDK WBT_InitChild(callback): as WBT_InitParent (WBT_InitParent), but
 * stores -1 through WBT_SetOwnAid and sets both packet sizes to 0. The
 * callback becomes the system command's callback; WFS_Init
 * passes WFSi_OnChildSystemCallback, the file-share child's. */
void WBT_InitChild(WBTCallback callback) {
    OSIntrMode saved = OS_DisableInterrupts();
    int i;
    WBTWork *work;
    WBTCommand cmd;

    if (sWbtBssTail.initialized == 1) {
        OS_RestoreInterrupts(saved);
        return;
    }
    sWbtBssTail.initialized = 1;
    WBT_SetOwnAid(-1);
    WBTi_SetBlockInfoListHead(0);
    work = WBTi_GetWork();
    work->cmd.command = WBT_CMD_REQ_NONE;
    work->cmd.target_bmp = 0;
    work->cmd.peer_bmp = 0;
    work->cmd.callback = 0;
    work->system_cmd.command = WBT_CMD_REQ_NONE;
    work->system_cmd.target_bmp = 0;
    work->system_cmd.peer_bmp = 0;
    work->system_cmd.callback = callback;
    for (i = 0; i < WBT_MAX_PEERS; i++) {
        work->peer[i].last_cmd_counter = 0;
    }
    cmd.command = WBT_CMD_REQ_NONE;
    WBTi_QueueCommand(&cmd);
    WBTi_ResetCommandCounter();
    WBTi_SetOwnPacketSize(0);
    WBTi_SetPeerPacketSize(0);
    OS_RestoreInterrupts(saved);
}

/* NitroSDK WBT_End: the teardown twin of WBT_InitParent (WBT_InitParent) and
 * WBT_InitChild (WBT_InitChild). Once initialized (sWbtBssTail), clear the
 * flag, store -1 through WBT_SetOwnAid (the parent stores 0 there, a child -1),
 * reset the running and system commands of the WBTWork that WBTi_GetWork
 * returns, forget each peer's last command counter, queue an empty command
 * (WBTi_QueueCommand copies its 0x9c bytes into queued_cmd) and set both packet
 * sizes (WBTi_SetOwnPacketSize, WBTi_SetPeerPacketSize) to -1. */
void WBT_End(void) {
    OSIntrMode saved = OS_DisableInterrupts();
    WBTWork *work;
    int i;
    WBTCommand cmd;
    if (sWbtBssTail.initialized == 0) {
        OS_RestoreInterrupts(saved);
        return;
    }
    sWbtBssTail.initialized = 0;
    WBT_SetOwnAid(-1);
    WBTi_SetBlockInfoListHead(0);
    work = WBTi_GetWork();
    work->cmd.command = WBT_CMD_REQ_NONE;
    work->cmd.target_bmp = 0;
    work->cmd.peer_bmp = 0;
    work->cmd.callback = 0;
    work->system_cmd.command = WBT_CMD_REQ_NONE;
    work->system_cmd.target_bmp = 0;
    work->system_cmd.peer_bmp = 0;
    work->system_cmd.callback = 0;
    for (i = 0; i < WBT_MAX_PEERS; i++) {
        work->peer[i].last_cmd_counter = 0;
    }
    cmd.command = WBT_CMD_REQ_NONE;
    WBTi_QueueCommand(&cmd);
    WBTi_ResetCommandCounter();
    WBTi_SetOwnPacketSize(-1);
    WBTi_SetPeerPacketSize(-1);
    OS_RestoreInterrupts(saved);
}

/* The tail of the ARM9 .bss: the WBT child-thread state at the base, then a
   WM block and newlib's __cs/__atexit/signal state. One object so the
   configured interior labels keep their addresses. */
WbtBssBlob sWbtBssTail;

int WBT_MpParentSendHook(void *sendbuf, int send_size) {
    unsigned short r = 0;
    if (send_size > 0 && sendbuf != 0) {
        r = WBTi_MakeParentSendPacket(sendbuf, send_size);
    }
    return r;
}

void WBT_MpParentRecvHook(int a, int b, int c) {
    if (a == 0)
        return;
    if (b == 0)
        return;
    if (b == WBT_TARGET_BMP_ALL)
        return;
    WBTi_ParentRecvPacket(c, a, b);
}

/* No return statement when there is no room or no buffer: the ROM returns
 * from that path with r0 untouched, so a send_size <= 0 call gets the buffer
 * address back as its "length" (and a null buffer 0). Spelling that as
 * `return (int)sendbuf` would need a cast the SDK's void * buffer never
 * otherwise takes; WBT_MpParentSendHook returns 0 on the same path. */
int WBT_MpChildSendHook(void *sendbuf, int send_size) {
    if (send_size > 0 && sendbuf != 0)
        return WBTi_MakeChildSendPacket(sendbuf, send_size);
}

void WBT_MpChildRecvHook(int a, int b) {
    if (a == 0)
        return;
    if (b == 0)
        return;
    if (b == WBT_TARGET_BMP_ALL)
        return;
    WBTi_ChildRecvPacket(a, b);
}
