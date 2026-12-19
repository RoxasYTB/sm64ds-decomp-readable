//cpp
/* The ARM9 sound command queue (the Nitro SDK's SND_command.c), in arm9
 * .text.
 *
 * The 256 SNDCommand records start on the free list. SND_AllocCommand takes
 * one, SND_PushCommand appends it to the reserve list, and
 * SND_FlushCommand hands the whole reserve list to the ARM7 over the sound
 * PXI FIFO and parks it in the waiting queue. SND_RecvCommandReply takes
 * back each list the ARM7 has finished, as counted by the shared work's
 * finished-command tag, and returns its records to the free list.
 *
 * pret's pokediamond SND_command.c defines these fifteen functions in this
 * order. mwccarm emits the bodies in reverse, so the ROM runs from the
 * static AllocCommand up to SND_CommandInit.
 * This SDK is older than pret's. Nothing disables interrupts around the
 * lists, nothing spins with OS_SpinWait while the FIFO is full, and
 * SND_FlushCommand has no SND_CMD_FLAG_IMMEDIATE. There is no
 * IsCommandAvailable: SND_AllocCommand and InitPXI give up when
 * OS_IsRunOnEmulator says so.
 */
#include "types.h"
#include "nitro/os/cache.h"
#include "nitro/os/system.h"
#include "nitro/os/emulator.h"
#include "nitro/snd/command.h"
#include "nitro/pxi/fifo.h"

#define SND_TAG_HALF_RANGE 0x80000000 /* tags are compared modulo 2^32: a difference below this means "later" */
#define SND_PXI_POLL_CYCLES 100 /* OS_SpinWait cycles between polls of the ARM7 sound callback */

typedef int BOOL;
#define FALSE 0

extern "C" {

#define SND_CMD_COUNT 256
#define SND_CMD_WAIT_QUEUE_COUNT 8
#define SND_CMD_FLAG_NOBLOCK 0x0
#define SND_CMD_FLAG_BLOCK 0x1
/* This SDK's number for pret's SND_CMD_SET_SHARED_WORK (0x1d). */
#define SND_CMD_SET_SHARED_WORK 0x19

/* ARM7 status block. 32-byte aligned: SND_CommandInit flushes it and the
 * readers invalidate the whole block. */
typedef struct {
    s16 variable[16];
    u32 tickCounter;
} SNDSharedPlayer;

typedef struct {
    u32 finishCommandTag;
    u32 playerStatus;
    u16 channelStatus;
    u16 captureStatus;
    u32 padding[5];
    SNDSharedPlayer player[16];
    s16 globalVariable[16];
} SNDSharedWork;

/* C linkage: a C++ definition of these POD objects emits an empty __sinit. */
#pragma cplusplus off
SNDCommand *sSndFreeList; /* sFreeList */
u32 sFinishedTag;         /* sFinishedTag */
SNDCommand *sReserveList; /* sReserveList */
SNDCommand *sReserveListEnd; /* sReserveListEnd */
SNDCommand *sFreeListEnd; /* sFreeListEnd */
s32 sWaitingCommandListQueueRead;         /* sWaitingCommandListQueueRead */
s32 sWaitingCommandListQueueWrite;         /* sWaitingCommandListQueueWrite */
s32 sWaitingCommandListCount;         /* sWaitingCommandListCount */
u32 sCurrentTag;         /* sCurrentTag */
SNDCommand *sWaitingCommandListQueue[SND_CMD_WAIT_QUEUE_COUNT + 1];
SNDSharedWork sSharedWork __attribute__((aligned(32)));
SNDCommand sCommandArray[SND_CMD_COUNT];
#pragma cplusplus on

extern SNDCommand sCommandArrayLast;     /* sCommandArray[SND_CMD_COUNT - 1] */
extern SNDSharedWork *SNDi_SharedWork; /* SNDi_SharedWork */

void SNDi_CallAlarmHandler(s32 idx);
void SNDi_InitSharedWork(SNDSharedWork *sw);
u32 SNDi_GetFinishedCommandTag(void);

SNDCommand *SND_AllocCommand(u32 flags);
void SND_PushCommand(SNDCommand *cmd);
int SND_FlushCommand(u32 flags);
const SNDCommand *SND_RecvCommandReply(u32 flags);
int SND_IsFinishedCommandTag(u32 tag);
s32 SND_CountFreeCommand(void);
s32 SND_CountReservedCommand(void);
s32 SND_CountWaitingCommand(void);

void InitPXI(void);
void RequestCommandProc(void);
SNDCommand *AllocCommand(void);

void SND_CommandInit(void) {
    int i;
    SNDCommand *cmd;

    InitPXI();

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

const SNDCommand *SND_RecvCommandReply(u32 flags) {
    SNDCommand *queueRead;
    SNDCommand *cur;
    s32 read;

    if (flags == SND_CMD_FLAG_NOBLOCK) {
        if (SNDi_GetFinishedCommandTag() == sFinishedTag)
            return 0;
    } else {
        while (SNDi_GetFinishedCommandTag() == sFinishedTag) {
        }
    }

    read = sWaitingCommandListQueueRead;
    queueRead = sWaitingCommandListQueue[read];
    sWaitingCommandListQueueRead = ++read;
    if (read > SND_CMD_WAIT_QUEUE_COUNT)
        sWaitingCommandListQueueRead = 0;

    cur = queueRead;
    while (cur->next != 0)
        cur = cur->next;

    if (sFreeListEnd != 0)
        sFreeListEnd->next = queueRead;
    else
        sSndFreeList = queueRead;

    sFreeListEnd = cur;
    sWaitingCommandListCount--;
    sFinishedTag++;
    return queueRead;
}

SNDCommand *SND_AllocCommand(u32 flags) {
    SNDCommand *cmd;

    if (OS_IsRunOnEmulator())
        return 0;

    cmd = AllocCommand();
    if (cmd != 0)
        return cmd;

    if (flags == SND_CMD_FLAG_NOBLOCK)
        return 0;

    if (SND_CountWaitingCommand() > 0) {
        while (SND_RecvCommandReply(SND_CMD_FLAG_NOBLOCK) != 0) {
        }

        cmd = AllocCommand();
        if (cmd != 0)
            return cmd;
    } else {
        SND_FlushCommand(SND_CMD_FLAG_BLOCK);
    }

    RequestCommandProc();

    do {
        SND_RecvCommandReply(SND_CMD_FLAG_BLOCK);
        cmd = AllocCommand();
    } while (cmd == 0);
    return cmd;
}

void SND_PushCommand(SNDCommand *cmd) {
    if (sReserveListEnd == 0) {
        sReserveListEnd = cmd;
        sReserveList = cmd;
    } else {
        sReserveListEnd->next = cmd;
        sReserveListEnd = cmd;
    }

    cmd->next = 0;
}

int SND_FlushCommand(u32 flags) {
    if (sReserveList == 0)
        return 1;

    if (sWaitingCommandListCount >= SND_CMD_WAIT_QUEUE_COUNT) {
        if (flags == SND_CMD_FLAG_NOBLOCK)
            return 0;

        do {
            SND_RecvCommandReply(SND_CMD_FLAG_BLOCK);
        } while (sWaitingCommandListCount >= SND_CMD_WAIT_QUEUE_COUNT);
    }

    DC_FlushRange(sCommandArray, SND_CMD_COUNT * sizeof(SNDCommand));

    if (PXI_SendWordByFifo(PXI_FIFO_TAG_SOUND, (u32)sReserveList, FALSE) < 0) {
        if (flags == SND_CMD_FLAG_NOBLOCK)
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

void SND_WaitForCommandProc(u32 tag) {
    if (SND_IsFinishedCommandTag(tag))
        return;

    while (SND_RecvCommandReply(SND_CMD_FLAG_NOBLOCK) != 0) {
    }

    if (SND_IsFinishedCommandTag(tag))
        return;

    RequestCommandProc();

    if (SND_IsFinishedCommandTag(tag))
        return;

    do {
        SND_RecvCommandReply(SND_CMD_FLAG_BLOCK);
    } while (SND_IsFinishedCommandTag(tag) == 0);
}

u32 SND_GetCurrentCommandTag(void) {
    u32 retval;
    if (sReserveList == 0)
        retval = sFinishedTag;
    else
        retval = sCurrentTag;
    return retval;
}

int SND_IsFinishedCommandTag(u32 tag) {
    if (tag > sFinishedTag)
        return tag - sFinishedTag >= SND_TAG_HALF_RANGE;
    else
        return sFinishedTag - tag < SND_TAG_HALF_RANGE;
}

s32 SND_CountFreeCommand(void) {
    s32 count = 0;
    for (SNDCommand *cmd = sSndFreeList; cmd != 0; cmd = cmd->next)
        count++;
    return count;
}

s32 SND_CountReservedCommand(void) {
    s32 count = 0;
    for (SNDCommand *cmd = sReserveList; cmd != 0; cmd = cmd->next)
        count++;
    return count;
}

s32 SND_CountWaitingCommand(void) {
    return SND_CMD_COUNT - SND_CountFreeCommand() - SND_CountReservedCommand();
}

void PxiFifoCallback(PXIFifoTag tag, u32 data, BOOL err) {
    OSIntrMode saved = OS_DisableInterrupts();
    SNDi_CallAlarmHandler(data);
    OS_RestoreInterrupts(saved);
}

void InitPXI(void) {
    PXI_SetFifoRecvCallback(PXI_FIFO_TAG_SOUND, PxiFifoCallback);

    if (OS_IsRunOnEmulator())
        return;

    if (PXI_IsCallbackReady(PXI_FIFO_TAG_SOUND, PXI_PROC_ARM7))
        return;

    do {
        OS_SpinWait(SND_PXI_POLL_CYCLES);
    } while (!PXI_IsCallbackReady(PXI_FIFO_TAG_SOUND, PXI_PROC_ARM7));
}

void RequestCommandProc(void) {
    while (PXI_SendWordByFifo(PXI_FIFO_TAG_SOUND, 0, FALSE) < 0) {
    }
}

SNDCommand *AllocCommand(void) {
    SNDCommand *retval = sSndFreeList;
    if (retval == 0)
        return 0;

    sSndFreeList = retval->next;
    if (sSndFreeList == 0)
        sFreeListEnd = 0;
    return retval;
}
}
