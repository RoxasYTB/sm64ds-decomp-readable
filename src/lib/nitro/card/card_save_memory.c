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

void CARDi_WriteAndVerifyBackupCore(CARDiCommon* p);
void CARDi_ReadBackupCore(CARDiCommon* p);
void CARDi_IdentifyBackupCore(CARDiCommon* p);
struct CardBackupDesc* CARDi_FindBackupSpec(int arg);
void CARDi_SelectBackupSpec(int arg);
extern const struct CardBackupDesc sBackupSpecTable[];

void CARDi_EndTask(CARDiCommon* p)
{
    MIDmaCallback callback = p->callback;
    void* arg = p->callback_arg;
    OSIntrMode mask = OS_DisableInterrupts();
    p->flag &= ~(CARD_STAT_BUSY | CARD_STAT_TASK);
    OS_WakeupThread(&p->busy_q);
    if (p->flag & CARD_STAT_RECV) {
        OS_WakeupThreadDirect(&p->thread);
    }
    OS_RestoreInterrupts(mask);
    if (callback != 0) {
        callback(arg);
    }
}

void CARDi_IdentifyBackupCore(CARDiCommon* p)
{
    p->cmd->type = CARD_GetCurrentBackupType();
    CARDi_Request(p, CARD_REQ_IDENTIFY, 1);
    CARDi_EndTask(p);
}

void CARDi_ReadBackupCore(CARDiCommon* p)
{
    u32 len;

    do {
        len = p->len;
        if (len > sizeof(p->backup_cache_page_buf))
            len = sizeof(p->backup_cache_page_buf);
        DC_InvalidateRange(p->backup_cache_page_buf, sizeof(p->backup_cache_page_buf));
        p->cmd->src = p->src;
        p->cmd->dest = (u32)p->backup_cache_page_buf;
        p->cmd->len = len;
        if (!CARDi_Request(p, CARD_REQ_READ_BACKUP, 1))
            break;
        MI_CpuCopy8(p->backup_cache_page_buf, (void*)p->dst, len);
        p->src += len;
        p->dst += len;
        p->len -= len;
    } while (p->len != 0);

    CARDi_EndTask(p);
}

void CARDi_WriteAndVerifyBackupCore(CARDiCommon* p)
{
    do {
        u32 len = p->len;
        if (len > sizeof(p->backup_cache_page_buf))
            len = sizeof(p->backup_cache_page_buf);
        MI_CpuCopy8((const void*)p->src, p->backup_cache_page_buf, len);
        DC_FlushRange(p->backup_cache_page_buf, len);
        DC_WaitWriteBufferEmpty();
        p->cmd->src = (u32)p->backup_cache_page_buf;
        p->cmd->dest = p->dst;
        p->cmd->len = len;
        if (!CARDi_Request(p, CARD_REQ_PROGRAM_BACKUP, CARD_PROGRAM_RETRIES))
            break;
        if (!CARDi_Request(p, CARD_REQ_VERIFY_BACKUP, 1))
            break;
        p->src += len;
        p->dst += len;
        p->len -= len;
    } while (p->len != 0);
    CARDi_EndTask(p);
}

int CARDi_ReadBackup(u32 src, void* dst, u32 len, MIDmaCallback callback, void* arg, int is_async)
{
    CARDiCommon* const p = &g_card_common;

    {
        OSIntrMode mask = OS_DisableInterrupts();
        while (p->flag & CARD_STAT_BUSY)
            OS_SleepThread(&p->busy_q);
        p->flag |= CARD_STAT_BUSY;
        OS_RestoreInterrupts(mask);
    }

    p->src = src;
    p->dst = (u32)dst;
    p->len = len;
    p->callback = callback;
    p->callback_arg = arg;
    if (is_async) {
        CARDi_SetTask(CARDi_ReadBackupCore);
        return 1;
    }
    g_card_common.cur_th = OSi_ThreadInfo.current;
    CARDi_ReadBackupCore(p);
    return p->cmd->result == CARD_RESULT_SUCCESS;
}

int CARDi_WriteAndVerifyBackup(
        u32 dst, const void* src, u32 len, MIDmaCallback callback, void* arg, int is_async
)
{
    CARDiCommon* const p = &g_card_common;

    {
        OSIntrMode mask = OS_DisableInterrupts();
        while (p->flag & CARD_STAT_BUSY)
            OS_SleepThread(&p->busy_q);
        p->flag |= CARD_STAT_BUSY;
        OS_RestoreInterrupts(mask);
    }

    p->src = (u32)src;
    p->dst = dst;
    p->len = len;
    p->callback = callback;
    p->callback_arg = arg;
    if (is_async) {
        CARDi_SetTask(CARDi_WriteAndVerifyBackupCore);
        return 1;
    }
    g_card_common.cur_th = OSi_ThreadInfo.current;
    CARDi_WriteAndVerifyBackupCore(p);
    return p->cmd->result == CARD_RESULT_SUCCESS;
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
    CARDiCommon* const p = &g_card_common;

    {
        OSIntrMode mask = OS_DisableInterrupts();
        while (p->flag & CARD_STAT_BUSY)
            OS_SleepThread(&p->busy_q);
        p->flag |= CARD_STAT_BUSY;
        OS_RestoreInterrupts(mask);
    }

    CARDi_SelectBackupSpec(type);
    p->callback = 0;
    p->callback_arg = 0;
    g_card_common.cur_th = OSi_ThreadInfo.current;
    CARDi_IdentifyBackupCore(p);
}

struct CardBackupDesc* CARDi_FindBackupSpec(int arg)
{
    const struct CardBackupDesc* p = sBackupSpecTable;
    for (;;) {
        if (p->type == arg) {
            return (struct CardBackupDesc*)p;
        }
        if (p->type == 0) {
            return 0;
        }
        p++;
    }
}

void CARDi_SelectBackupSpec(int arg)
{
    struct CardBackupDesc* p = CARDi_FindBackupSpec(arg);
    gCurrentBackupSpec = p;
    sCurrentBackupAddrWidth = p->addrWidth;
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
