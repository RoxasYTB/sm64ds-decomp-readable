#include "base_types.h"
#include "nitro/os/os_cpu_mode.h"
#include "nitro/os/os_cache_ops.h"
#include "nitro/card/card_core.h"
#include "nitro/mi/mi_memory_ops.h"
#include "nitro/card/card_save_memory_spec.h"

#define CARD_PROGRAM_RETRIES 10

struct CardBackupDesc* gCurrentBackupSpec;
unsigned int sCurrentBackupAddrWidth;
unsigned int sCardBackupUnused[6];

void CARDi_WriteAndVerifyBackupCore(CARDiCommon* cursor);
void CARDi_ReadBackupCore(CARDiCommon* cursor);
void CARDi_IdentifyBackupCore(CARDiCommon* cursor);
struct CardBackupDesc* CARDi_FindBackupSpec(int argument);
void CARDi_SelectBackupSpec(int argument);
extern const struct CardBackupDesc sBackupSpecTable[];

void CARDi_EndTask(CARDiCommon* cursor)
{
    MIDmaCallback callback = cursor->callback;
    void* argument = cursor->callback_arg;
    OSIntrMode bit_mask = OS_DisableInterrupts();
    cursor->flag &= ~(CARD_STAT_BUSY | CARD_STAT_TASK);
    OS_WakeupThread(&cursor->busy_q);
    if (cursor->flag & CARD_STAT_RECV) {
        OS_WakeupThreadDirect(&cursor->thread);
    }
    OS_RestoreInterrupts(bit_mask);
    if (callback != 0) {
        callback(argument);
    }
}

void CARDi_IdentifyBackupCore(CARDiCommon* cursor)
{
    cursor->cmd->type = CARD_GetCurrentBackupType();
    CARDi_Request(cursor, CARD_REQ_IDENTIFY, 1);
    CARDi_EndTask(cursor);
}

void CARDi_ReadBackupCore(CARDiCommon* cursor)
{
    u32 len;

    do {
        len = cursor->len;
        if (len > sizeof(cursor->backup_cache_page_buf))
            len = sizeof(cursor->backup_cache_page_buf);
        DC_InvalidateRange(cursor->backup_cache_page_buf, sizeof(cursor->backup_cache_page_buf));
        cursor->cmd->src = cursor->src;
        cursor->cmd->dest = (u32)cursor->backup_cache_page_buf;
        cursor->cmd->len = len;
        if (!CARDi_Request(cursor, CARD_REQ_READ_BACKUP, 1))
            break;
        MI_CpuCopy8(cursor->backup_cache_page_buf, (void*)cursor->dst, len);
        cursor->src += len;
        cursor->dst += len;
        cursor->len -= len;
    } while (cursor->len != 0);

    CARDi_EndTask(cursor);
}

void CARDi_WriteAndVerifyBackupCore(CARDiCommon* cursor)
{
    do {
        u32 len = cursor->len;
        if (len > sizeof(cursor->backup_cache_page_buf))
            len = sizeof(cursor->backup_cache_page_buf);
        MI_CpuCopy8((const void*)cursor->src, cursor->backup_cache_page_buf, len);
        DC_FlushRange(cursor->backup_cache_page_buf, len);
        DC_WaitWriteBufferEmpty();
        cursor->cmd->src = (u32)cursor->backup_cache_page_buf;
        cursor->cmd->dest = cursor->dst;
        cursor->cmd->len = len;
        if (!CARDi_Request(cursor, CARD_REQ_PROGRAM_BACKUP, CARD_PROGRAM_RETRIES))
            break;
        if (!CARDi_Request(cursor, CARD_REQ_VERIFY_BACKUP, 1))
            break;
        cursor->src += len;
        cursor->dst += len;
        cursor->len -= len;
    } while (cursor->len != 0);
    CARDi_EndTask(cursor);
}

int CARDi_ReadBackup(u32 src, void* dst, u32 len, MIDmaCallback callback, void* argument, int is_async)
{
    CARDiCommon* const cursor = &g_card_common;

    {
        OSIntrMode bit_mask = OS_DisableInterrupts();
        while (cursor->flag & CARD_STAT_BUSY)
            OS_SleepThread(&cursor->busy_q);
        cursor->flag |= CARD_STAT_BUSY;
        OS_RestoreInterrupts(bit_mask);
    }

    cursor->src = src;
    cursor->dst = (u32)dst;
    cursor->len = len;
    cursor->callback = callback;
    cursor->callback_arg = argument;
    if (is_async) {
        CARDi_SetTask(CARDi_ReadBackupCore);
        return 1;
    }
    g_card_common.cur_th = OSi_ThreadInfo.current;
    CARDi_ReadBackupCore(cursor);
    return cursor->cmd->result == CARD_RESULT_SUCCESS;
}

int CARDi_WriteAndVerifyBackup(
        u32 dst, const void* src, u32 len, MIDmaCallback callback, void* argument, int is_async
)
{
    CARDiCommon* const cursor = &g_card_common;

    {
        OSIntrMode bit_mask = OS_DisableInterrupts();
        while (cursor->flag & CARD_STAT_BUSY)
            OS_SleepThread(&cursor->busy_q);
        cursor->flag |= CARD_STAT_BUSY;
        OS_RestoreInterrupts(bit_mask);
    }

    cursor->src = (u32)src;
    cursor->dst = dst;
    cursor->len = len;
    cursor->callback = callback;
    cursor->callback_arg = argument;
    if (is_async) {
        CARDi_SetTask(CARDi_WriteAndVerifyBackupCore);
        return 1;
    }
    g_card_common.cur_th = OSi_ThreadInfo.current;
    CARDi_WriteAndVerifyBackupCore(cursor);
    return cursor->cmd->result == CARD_RESULT_SUCCESS;
}

int CARD_GetCurrentBackupType(void)
{
    return gCurrentBackupSpec->type;
}

u32 CARD_GetBackupTotalSize(void)
{
    return gCurrentBackupSpec->totalSize;
}

void CARD_IdentifyBackup(int type)
{
    CARDiCommon* const cursor = &g_card_common;

    {
        OSIntrMode bit_mask = OS_DisableInterrupts();
        while (cursor->flag & CARD_STAT_BUSY)
            OS_SleepThread(&cursor->busy_q);
        cursor->flag |= CARD_STAT_BUSY;
        OS_RestoreInterrupts(bit_mask);
    }

    CARDi_SelectBackupSpec(type);
    cursor->callback = 0;
    cursor->callback_arg = 0;
    g_card_common.cur_th = OSi_ThreadInfo.current;
    CARDi_IdentifyBackupCore(cursor);
}

struct CardBackupDesc* CARDi_FindBackupSpec(int argument)
{
    const struct CardBackupDesc* cursor = sBackupSpecTable;
    for (;;) {
        if (cursor->type == argument) {
            return (struct CardBackupDesc*)cursor;
        }
        if (cursor->type == 0) {
            return 0;
        }
        cursor++;
    }
}

void CARDi_SelectBackupSpec(int argument)
{
    struct CardBackupDesc* cursor = CARDi_FindBackupSpec(argument);
    gCurrentBackupSpec = cursor;
    sCurrentBackupAddrWidth = cursor->addrWidth;
}

const struct CardBackupDesc sBackupSpecTable[] = {
    { 0x00000901, 0x00000200, { 0x00, 0x02, 0x00, 0x00, 0x10, 0x00 }, 0x0001, { 0x4f } },
    { 0x00000d01, 0x00002000, { 0x00, 0x20, 0x00, 0x00, 0x20, 0x00 }, 0x0002, { 0x4f } },
    { 0x00001202, 0x00040000, { 0x00, 0x00, 0x01, 0x00, 0x00, 0x01 }, 0x0003, { 0x4f, 0,    0,    0,    0x8a,
                                                                                0x01, 0,    0,    0x70, 0x12,
                                                                                0,    0,    0x98, 0x34, 0x01,
                                                                                0,    0x98, 0x34, 0x01, 0,
                                                                                0x70, 0x12 } },
    { 0 },
};
