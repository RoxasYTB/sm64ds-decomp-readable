#include "base_types.h"
#include "game/game_decls.h"
#include "engine/save/save_file.h"
#include "nitro/card/card_core.h"
#include "nitro/os/os_spin_locks.h"
#include "nitro/mi/mi_memory_ops.h"
#include "engine/link/wireless_session.h"

#define SAVE_SUM_SHIFT_MASK 0xFFFE
#define SAVE_BYTE_MASK      0xFF

#define SAVE_CHECKSUM_SIZE 2
#define SAVE_MAGIC_SIZE    8
#define SAVE_HEADER_SIZE   10
#define OS_LOCK_ID_ERROR   (-3)

extern "C" {
int link_get_mode(void);
u32 CARD_GetBackupTotalSize(void);
int CARDi_ReadBackup(u32 src, void* dst, u32 len, MIDmaCallback callback, void* argument, int is_async);
int CARDi_WriteAndVerifyBackup(
        u32 dst, const void* src, u32 len, MIDmaCallback callback, void* argument, int is_async
);
void CARD_Init(void);
void CARD_IdentifyBackup(int type);
}

u8 g_save_magic[SAVE_MAGIC_SIZE];

void init_save_card(int type, unsigned char* magic)
{
    int i;
    unsigned char* d;
    if (link_get_mode() == LINK_MODE_CHILD)
        return;
    CARD_Init();
    CARD_IdentifyBackup(type);
    MI_CpuClear8(g_save_magic, SAVE_MAGIC_SIZE);
    d = g_save_magic;
    for (i = 0; i < SAVE_MAGIC_SIZE; i++) {
        unsigned char c = magic[i];
        if (c == 0)
            return;
        *d++ = c;
    }
}

int SaveImage::save_data_to_cart(char* data, u32 size, u32 fileID)
{
    int lockID;
    u16 checksum = 0;
    u32 freeVal;
    int attempt;
    u32 hdr_off, data_off;
    u32 need;
    u32 new_base;
    u32 hdr_off2, data_off2;
    int attempt_b;

    if (link_get_mode() == LINK_MODE_CHILD)
        return 1;

    freeVal = CARD_GetBackupTotalSize() >> 1;
    need = fileID << 7;
    if (freeVal <= need)
        return 1;
    if (size > freeVal - need - SAVE_HEADER_SIZE)
        return 1;

    checksum = 0;
    {
        int i = 0;
        u16 acc = 0;
        const u8* t = g_save_magic;
        do {
            u8 c = *t;
            i++;
            acc = (acc + c);
            t++;
        } while (i < SAVE_MAGIC_SIZE);
        checksum = acc;
    }

    {
        u32 i;
        for (i = 0; i < size; i++) {
            checksum = (((checksum << 1) & SAVE_SUM_SHIFT_MASK) | ((checksum >> 15) & 1));
            checksum = (checksum ^ (((u8)data[i]) & SAVE_BYTE_MASK));
        }
    }

    lockID = OS_GetLockID();
    if (lockID == OS_LOCK_ID_ERROR)
        return 1;

    CARD_LockBackup(lockID);

    attempt = 0;
    hdr_off = need + SAVE_CHECKSUM_SIZE;
    data_off = need + SAVE_HEADER_SIZE;
    while (CARDi_WriteAndVerifyBackup(need, &checksum, SAVE_CHECKSUM_SIZE, 0, 0, 0) != 1
           || CARDi_WriteAndVerifyBackup(hdr_off, g_save_magic, SAVE_MAGIC_SIZE, 0, 0, 0) != 1
           || CARDi_WriteAndVerifyBackup(data_off, data, size, 0, 0, 0) != 1) {
        attempt++;
        if (attempt > 0) {
            CARD_UnlockBackup(lockID);
            OS_ReleaseLockID(lockID);
            return 1;
        }
    }

    CARD_UnlockBackup(lockID);
    CARD_LockBackup(lockID);

    attempt_b = 0;
    new_base = freeVal + need;
    hdr_off2 = new_base + SAVE_CHECKSUM_SIZE;
    data_off2 = new_base + SAVE_HEADER_SIZE;
    while (CARDi_WriteAndVerifyBackup(new_base, &checksum, SAVE_CHECKSUM_SIZE, 0, 0, 0) != 1
           || CARDi_WriteAndVerifyBackup(hdr_off2, g_save_magic, SAVE_MAGIC_SIZE, 0, 0, 0) != 1
           || CARDi_WriteAndVerifyBackup(data_off2, data, size, 0, 0, 0) != 1) {
        attempt_b++;
        if (attempt_b > 0) {
            CARD_UnlockBackup(lockID);
            OS_ReleaseLockID(lockID);
            return 1;
        }
    }

    CARD_UnlockBackup(lockID);
    OS_ReleaseLockID(lockID);
    return 0;
}

int SaveImage::read_data_from_cart(char* buf, u32 len, u32 slot)
{
    u16 checksum;
    int lock;
    u32 half;
    int ok;
    u16 crc;
    u8 magic[SAVE_MAGIC_SIZE];
    s32 attempt;
    u32 magic_offset;
    u32 data_offset;
    u32 off;
    u32 offset_b;
    u32 magic_offset_b;
    s32 attempt_b;
    u32 data_offset_b;
    int i;
    u32 j;
    const u8* pd;
    const u8* pm;

    crc = 0;
    if (link_get_mode() == LINK_MODE_CHILD)
        return 1;
    half = CARD_GetBackupTotalSize() >> 1;
    off = slot << 7;
    if (half <= off)
        return 1;
    if (len > half - off - SAVE_HEADER_SIZE)
        return 1;
    lock = OS_GetLockID();
    if (lock == OS_LOCK_ID_ERROR)
        return 1;
    CARD_LockBackup(lock);
    attempt = 0;
    magic_offset = off + SAVE_CHECKSUM_SIZE;
    data_offset = off + SAVE_HEADER_SIZE;
    while (CARDi_ReadBackup(off, &crc, SAVE_CHECKSUM_SIZE, 0, 0, 0) != 1
           || CARDi_ReadBackup(magic_offset, magic, SAVE_MAGIC_SIZE, 0, 0, 0) != 1
           || CARDi_ReadBackup(data_offset, buf, len, 0, 0, 0) != 1) {
        attempt++;
        if (attempt > 0)
            break;
    }
    CARD_UnlockBackup(lock);
    if (attempt <= 0) {
        ok = 1;
        pd = g_save_magic;
        pm = magic;
        for (i = 0; i < SAVE_MAGIC_SIZE; i++, pd++, pm++) {
            if (*pm != *pd) {
                ok = 0;
                break;
            }
        }
        if (ok == 1) {
            checksum = 0;
            pd = g_save_magic;
            for (i = 0; i < SAVE_MAGIC_SIZE; i++, pd++)
                checksum = checksum + *pd;
            for (j = 0; j < len; j++) {
                checksum = (u16)(((checksum << 1) & SAVE_SUM_SHIFT_MASK) | ((checksum >> 15) & 1))
                        ^ ((u8)buf[j] & SAVE_BYTE_MASK);
            }
            if (checksum == crc) {
                OS_ReleaseLockID(lock);
                return 0;
            }
        }
    }
    CARD_LockBackup(lock);
    attempt_b = 0;
    offset_b = half + off;
    magic_offset_b = offset_b + SAVE_CHECKSUM_SIZE;
    data_offset_b = offset_b + SAVE_HEADER_SIZE;
    while (CARDi_ReadBackup(offset_b, &crc, SAVE_CHECKSUM_SIZE, 0, 0, 0) != 1
           || CARDi_ReadBackup(magic_offset_b, magic, SAVE_MAGIC_SIZE, 0, 0, 0) != 1
           || CARDi_ReadBackup(data_offset_b, buf, len, 0, 0, 0) != 1) {
        attempt_b++;
        if (attempt_b > 0) {
            CARD_UnlockBackup(lock);
            OS_ReleaseLockID(lock);
            return 1;
        }
    }
    CARD_UnlockBackup(lock);
    OS_ReleaseLockID(lock);
    pd = g_save_magic;
    pm = magic;
    for (i = 0; i < SAVE_MAGIC_SIZE; i++, pd++, pm++) {
        if (*pm != *pd)
            return (ok == 1) ? 1 : 2;
    }
    checksum = 0;
    pm = magic;
    for (i = 0; i < SAVE_MAGIC_SIZE; i++, pm++)
        checksum = checksum + *pm;
    for (j = 0; j < len; j++) {
        checksum = (u16)(((checksum << 1) & SAVE_SUM_SHIFT_MASK) | ((checksum >> 15) & 1)) ^ ((u8)buf[j] & SAVE_BYTE_MASK);
    }
    if (checksum == crc)
        return 0;
    return 1;
}
