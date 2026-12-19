#include "base_types.h"
#include "nitro/os/os_cache_ops.h"
#include "nitro/os/os_cpu_mode.h"
#include "nitro/os/os_console_type.h"
#include "nitro/snd/snd_commands.h"
#include "nitro/pxi/pxi_fifo_queue.h"

#define SND_TAG_HALF_RANGE 0x80000000
#define SND_PXI_POLL_CYCLES 100

typedef int BOOL;
#define FALSE 0

extern "C" {
#define SND_CMD_COUNT 256
#define SND_CMD_WAIT_QUEUE_COUNT 8
#define SND_CMD_FLAG_NOBLOCK 0x0
#define SND_CMD_FLAG_BLOCK 0x1
#define SND_CMD_SET_SHARED_WORK 0x19

typedef struct {
    s16 variable[16];
    u32 tick_counter;
} SNDSharedPlayer;

typedef struct {
    u32 finish_command_tag;
    u32 player_status;
    u16 channel_status;
    u16 capture_status;
    u32 padding[5];
    SNDSharedPlayer player[16];
    s16 global_variable[16];
} SNDSharedWork;

#pragma cplusplus off
SNDCommand* sSndFreeList;
u32 sFinishedTag;
SNDCommand* sReserveList;
SNDCommand* sReserveListEnd;
SNDCommand* sFreeListEnd;
s32 sWaitingCommandListQueueRead;
s32 sWaitingCommandListQueueWrite;
s32 sWaitingCommandListCount;
u32 sCurrentTag;
SNDCommand* sWaitingCommandListQueue[SND_CMD_WAIT_QUEUE_COUNT + 1];
SNDSharedWork sSharedWork __attribute__((aligned(32)));
SNDCommand sCommandArray[SND_CMD_COUNT];
#pragma cplusplus on

extern SNDCommand sCommandArrayLast;
extern SNDSharedWork* SNDi_SharedWork;

void SNDi_CallAlarmHandler(s32 idx);
void SNDi_InitSharedWork(SNDSharedWork* sw);
u32 SNDi_GetFinishedCommandTag(void);

SNDCommand* SND_AllocCommand(u32 flag_bits);
void SND_PushCommand(SNDCommand* cmd);
int SND_FlushCommand(u32 flag_bits);
const SNDCommand* SND_RecvCommandReply(u32 flag_bits);
int SND_IsFinishedCommandTag(u32 tag);
s32 SND_CountFreeCommand(void);
s32 SND_CountReservedCommand(void);
s32 SND_CountWaitingCommand(void);

void init_snd_pxi(void);
void process_requested_commands(void);
SNDCommand* alloc_snd_command(void);

void SND_CommandInit(void)
{
    int i;
    SNDCommand* cmd;

    init_snd_pxi();

    sSndFreeList = sCommandArray;
    for (i = 0; i < SND_CMD_COUNT - 1; i++)
        sCommandArray[i].next = &sCommandArray[i + 1];
    sCommandArray[SND_CMD_COUNT - 1].next = 0;
    sFreeListEnd = &sCommandArrayLast;

    sReserveList = 0;
    sReserveListEnd = 0;
    sWaitingCommandListCount = 0;
    sWaitingCommandListQueueRead = 0;
    sWaitingCommandListQueueWrite = 0;
    sCurrentTag = 1;
    sFinishedTag = 0;

    SNDi_SharedWork = &sSharedWork;
    SNDi_InitSharedWork(SNDi_SharedWork);

    cmd = SND_AllocCommand(SND_CMD_FLAG_BLOCK);
    if (cmd == 0)
        return;

    cmd->id = SND_CMD_SET_SHARED_WORK;
    cmd->arg[0] = (u32)SNDi_SharedWork;
    SND_PushCommand(cmd);
    SND_FlushCommand(SND_CMD_FLAG_BLOCK);
}

const SNDCommand* SND_RecvCommandReply(u32 flag_bits)
{
    SNDCommand* queue_read;
    SNDCommand* cur;
    s32 read;

    if (flag_bits == SND_CMD_FLAG_NOBLOCK) {
        if (SNDi_GetFinishedCommandTag() == sFinishedTag)
            return 0;
    } else {
        while (SNDi_GetFinishedCommandTag() == sFinishedTag) {
        }
    }

    read = sWaitingCommandListQueueRead;
    queue_read = sWaitingCommandListQueue[read];
    sWaitingCommandListQueueRead = ++read;
    if (read > SND_CMD_WAIT_QUEUE_COUNT)
        sWaitingCommandListQueueRead = 0;

    cur = queue_read;
    while (cur->next != 0)
        cur = cur->next;

    if (sFreeListEnd != 0)
        sFreeListEnd->next = queue_read;
    else
        sSndFreeList = queue_read;

    sFreeListEnd = cur;
    sWaitingCommandListCount--;
    sFinishedTag++;
    return queue_read;
}

SNDCommand* SND_AllocCommand(u32 flag_bits)
{
    SNDCommand* cmd;

    if (OS_IsRunOnEmulator())
        return 0;

    cmd = alloc_snd_command();
    if (cmd != 0)
        return cmd;

    if (flag_bits == SND_CMD_FLAG_NOBLOCK)
        return 0;

    if (SND_CountWaitingCommand() > 0) {
        while (SND_RecvCommandReply(SND_CMD_FLAG_NOBLOCK) != 0) {
        }

        cmd = alloc_snd_command();
        if (cmd != 0)
            return cmd;
    } else {
        SND_FlushCommand(SND_CMD_FLAG_BLOCK);
    }

    process_requested_commands();

    do {
        SND_RecvCommandReply(SND_CMD_FLAG_BLOCK);
        cmd = alloc_snd_command();
    } while (cmd == 0);
    return cmd;
}

void SND_PushCommand(SNDCommand* cmd)
{
    if (sReserveListEnd == 0) {
        sReserveListEnd = cmd;
        sReserveList = cmd;
    } else {
        sReserveListEnd->next = cmd;
        sReserveListEnd = cmd;
    }

    cmd->next = 0;
}

int SND_FlushCommand(u32 flag_bits)
{
    if (sReserveList == 0)
        return 1;

    if (sWaitingCommandListCount >= SND_CMD_WAIT_QUEUE_COUNT) {
        if (flag_bits == SND_CMD_FLAG_NOBLOCK)
            return 0;

        do {
            SND_RecvCommandReply(SND_CMD_FLAG_BLOCK);
        } while (sWaitingCommandListCount >= SND_CMD_WAIT_QUEUE_COUNT);
    }

    DC_FlushRange(sCommandArray, SND_CMD_COUNT * sizeof(SNDCommand));

    if (PXI_SendWordByFifo(PXI_FIFO_TAG_SOUND, (u32)sReserveList, FALSE) < 0) {
        if (flag_bits == SND_CMD_FLAG_NOBLOCK)
            return 0;

        while (PXI_SendWordByFifo(PXI_FIFO_TAG_SOUND, (u32)sReserveList, FALSE) < 0) {
        }
    }

    sWaitingCommandListQueue[sWaitingCommandListQueueWrite] = sReserveList;
    if (++sWaitingCommandListQueueWrite > SND_CMD_WAIT_QUEUE_COUNT)
        sWaitingCommandListQueueWrite = 0;

    sReserveList = 0;
    sReserveListEnd = 0;
    sWaitingCommandListCount++;
    sCurrentTag++;
    return 1;
}

void SND_WaitForCommandProc(u32 tag)
{
    if (SND_IsFinishedCommandTag(tag))
        return;

    while (SND_RecvCommandReply(SND_CMD_FLAG_NOBLOCK) != 0) {
    }

    if (SND_IsFinishedCommandTag(tag))
        return;

    process_requested_commands();

    if (SND_IsFinishedCommandTag(tag))
        return;

    do {
        SND_RecvCommandReply(SND_CMD_FLAG_BLOCK);
    } while (SND_IsFinishedCommandTag(tag) == 0);
}

u32 SND_GetCurrentCommandTag(void)
{
    u32 retval;
    if (sReserveList == 0)
        retval = sFinishedTag;
    else
        retval = sCurrentTag;
    return retval;
}

int SND_IsFinishedCommandTag(u32 tag)
{
    if (tag > sFinishedTag)
        return tag - sFinishedTag >= SND_TAG_HALF_RANGE;
    else
        return sFinishedTag - tag < SND_TAG_HALF_RANGE;
}

s32 SND_CountFreeCommand(void)
{
    s32 count = 0;
    for (SNDCommand* cmd = sSndFreeList; cmd != 0; cmd = cmd->next)
        count++;
    return count;
}

s32 SND_CountReservedCommand(void)
{
    s32 count = 0;
    for (SNDCommand* cmd = sReserveList; cmd != 0; cmd = cmd->next)
        count++;
    return count;
}

s32 SND_CountWaitingCommand(void)
{
    return SND_CMD_COUNT - SND_CountFreeCommand() - SND_CountReservedCommand();
}

void snd_pxi_callback(PXIFifoTag tag, u32 data, BOOL err)
{
    OSIntrMode saved = OS_DisableInterrupts();
    SNDi_CallAlarmHandler(data);
    OS_RestoreInterrupts(saved);
}

void init_snd_pxi(void)
{
    PXI_SetFifoRecvCallback(PXI_FIFO_TAG_SOUND, snd_pxi_callback);

    if (OS_IsRunOnEmulator())
        return;

    if (PXI_IsCallbackReady(PXI_FIFO_TAG_SOUND, PXI_PROC_ARM7))
        return;

    do {
        OS_SpinWait(SND_PXI_POLL_CYCLES);
    } while (!PXI_IsCallbackReady(PXI_FIFO_TAG_SOUND, PXI_PROC_ARM7));
}

void process_requested_commands(void)
{
    while (PXI_SendWordByFifo(PXI_FIFO_TAG_SOUND, 0, FALSE) < 0) {
    }
}

SNDCommand* alloc_snd_command(void)
{
    SNDCommand* retval = sSndFreeList;
    if (retval == 0)
        return 0;

    sSndFreeList = retval->next;
    if (sSndFreeList == 0)
        sFreeListEnd = 0;
    return retval;
}
}
