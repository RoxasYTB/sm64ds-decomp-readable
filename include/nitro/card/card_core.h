#ifndef NITRO_CARD_COMMON_H
#define NITRO_CARD_COMMON_H

#include "base_types.h"
#include "nitro/os/os_threads.h"
#include "nitro/pxi/pxi_fifo_queue.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef void (*MIDmaCallback)(void *);

#define CARD_RESULT_SUCCESS 0
#define CARD_RESULT_TIMEOUT 4

#define CARD_STAT_INIT 0x01
#define CARD_STAT_INIT_CMD 0x02
#define CARD_STAT_BUSY 0x04
#define CARD_STAT_TASK 0x08
#define CARD_STAT_RECV 0x10
#define CARD_STAT_REQ 0x20

#define CARD_REQ_INIT 0
#define CARD_REQ_IDENTIFY 2
#define CARD_REQ_READ_BACKUP 6
#define CARD_REQ_PROGRAM_BACKUP 8
#define CARD_REQ_VERIFY_BACKUP 9

typedef struct CARDiCommandArg {
    s32 result;
    s32 type;
    u32 id;
    u32 src;
    u32 dest;
    u32 len;
    u8 pad_18[8];
} CARDiCommandArg;

struct CARDiCommon;
typedef void (*CARDiTask)(struct CARDiCommon *);

typedef struct CARDiCommon {
    CARDiCommandArg *cmd;
    s32 command;
    volatile int lock_owner;
    volatile int lock_ref;
    u16 lock_queue;
    u16 pad12;
    int lock_target;
    u32 src;
    u32 dst;
    u32 len;
    u32 dma;
    MIDmaCallback callback;
    void *callback_arg;
    CARDiTask task_func;
    volatile u32 flag;
    int priority;
    OSThread thread;
    OSThread *cur_th;
    u16 busy_q;
    u16 pad_d6;
    u8 dummy[8];
    u8 backup_cache_page_buf[0x100];
} CARDiCommon;

extern CARDiCommon cardi_common;

void CARDi_SetTask(CARDiTask);
void CARDi_InitCommon(void);
int CARDi_WaitAsync(void);
void CARD_LockRom(u16);
void CARD_UnlockRom(u16);
void CARD_LockBackup(u16);
void CARD_UnlockBackup(u16);

int CARD_GetCurrentBackupType(void);

void CARDi_OnFifoRecv(PXIFifoTag, u32, int);
void CARDi_TaskThread(void *);
int CARDi_Request(CARDiCommon *, s32, s32);

void CARDi_EndTask(CARDiCommon *);

#ifdef __cplusplus
}
#endif

#endif
