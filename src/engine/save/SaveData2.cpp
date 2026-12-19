//cpp
/* arm9/SaveData2 -- the save-file manager's cart I/O, .text
 * SaveData::SaveDataToCart writes a block with an
 * 8-byte magic and a 16-bit rolling checksum to a primary and a mirror copy;
 * SaveData::ReadDataFromCart reads one back with the same checks, falling
 * back to the mirror. InitSaveCard sets the backup device up and stores the
 * magic both of them use. mwccarm emits .text in reverse source order, so
 * the definitions below run ROM-descending; the roster reads ROM-ascending.
 *
 *   ReadDataFromCart
 *   SaveDataToCart
 *   InitSaveCard
 */
#include "types.h"
#include "decl_common.h"
#include "SaveData.h"
#include "nitro/card/card_common.h"
#include "nitro/os/spinLock.h"
#include "nitro/mi/memory.h"
#include "Link.h"

#define SAVE_SUM_SHIFT_MASK 0xFFFE /* the checksum rotates left one bit: the shifted bits 1-15, then bit 15 goes to bit 0 */
#define SAVE_BYTE_MASK      0xFF

/* A cart block: its checksum, the magic, then the data. Two copies, one per
 * half of the backup. */
#define SAVE_CHECKSUM_SIZE 2
#define SAVE_MAGIC_SIZE    8
#define SAVE_HEADER_SIZE   10
#define OS_LOCK_ID_ERROR   (-3)

extern "C" {
int Link_GetMode(void);
u32 CARD_GetBackupTotalSize(void);
int CARDi_ReadBackup(u32 src, void *dst, u32 len, MIDmaCallback callback, void *arg, int is_async);
int CARDi_WriteAndVerifyBackup(u32 dst, const void *src, u32 len, MIDmaCallback callback, void *arg,
                  int is_async);
/* local extern: no include/ header declares the CARD backup setup. */
void CARD_Init(void);
void CARD_IdentifyBackup(int type);
}

/* The 8-byte save-block magic this TU alone writes and reads ("ds mario",
   zero-padded). Nothing else in arm9 or the overlays touches it. */
u8 gSaveMagic[SAVE_MAGIC_SIZE];

/* InitSaveCard(type, magic) -- the cart I/O pair's setup.
 *
 * NitroSDK CARD_Init, then CARD_IdentifyBackup(type), then keep `magic` up to
 * its NUL or 8 bytes, zero-padded, in gSaveMagic: the 8-byte magic
 * SaveDataToCart writes with each block and ReadDataFromCart checks. Nothing
 * else in arm9 or the overlays touches gSaveMagic. InitGame calls
 * it at boot with 0xd01 (CARD_BACKUP_TYPE_EEPROM_64KBITS: device 1, 2^13
 * bytes) and "ds mario". It returns at once in link mode 2
 * (Link_GetMode), the mode Link_Init gives a download-play child, but
 * never does at that call site: gLinkMode is still 0 then.
 */
void InitSaveCard(int type, unsigned char *magic) {
    int i;
    unsigned char *d;
    if (Link_GetMode() == LINK_MODE_CHILD)
        return;
    CARD_Init();
    CARD_IdentifyBackup(type);
    MI_CpuClear8(gSaveMagic, SAVE_MAGIC_SIZE);
    d = gSaveMagic;
    for (i = 0; i < SAVE_MAGIC_SIZE; i++) {
        unsigned char c = magic[i];
        if (c == 0)
            return;
        *d++ = c;
    }
}

/* SaveData::SaveDataToCart(char* data, u32 size, u32 fileID) -- static.
 *
 * Writes one block to the cart's backup memory with an 8-byte magic and a 16-bit
 * rolling checksum, to a primary and a mirror copy. Returns 0 on success -- the
 * opposite of the 1-is-success convention its callers use, which is why every one
 * of them inverts it.
 */
int SaveData::SaveDataToCart(char* data, u32 size, u32 fileID)
{
    int lockID;
    u16 sum = 0;
    u32 freeVal;
    int retry;
    u32 hdrOff, dataOff;
    u32 need;
    u32 newBase;
    u32 hdrOff2, dataOff2;
    int retry2;

    if (Link_GetMode() == LINK_MODE_CHILD)
        return 1;

    freeVal = CARD_GetBackupTotalSize() >> 1;
    need = fileID << 7;
    if (freeVal <= need)
        return 1;
    if (size > freeVal - need - SAVE_HEADER_SIZE)
        return 1;

    sum = 0;
    {
        int i = 0;
        u16 acc = 0;
        const u8* t = gSaveMagic;
        do {
            u8 c = *t;
            i++;
            acc = (acc + c);
            t++;
        } while (i < SAVE_MAGIC_SIZE);
        sum = acc;
    }

    {
        u32 i;
        for (i = 0; i < size; i++) {
            sum = (((sum << 1) & SAVE_SUM_SHIFT_MASK) | ((sum >> 15) & 1));
            sum = (sum ^ (((u8)data[i]) & SAVE_BYTE_MASK));
        }
    }

    lockID = OS_GetLockID();
    if (lockID == OS_LOCK_ID_ERROR)
        return 1;

    CARD_LockBackup(lockID);

    retry = 0;
    hdrOff = need + SAVE_CHECKSUM_SIZE;
    dataOff = need + SAVE_HEADER_SIZE;
    while (CARDi_WriteAndVerifyBackup(need, &sum, SAVE_CHECKSUM_SIZE, 0, 0, 0) != 1 ||
           CARDi_WriteAndVerifyBackup(hdrOff, gSaveMagic, SAVE_MAGIC_SIZE, 0, 0, 0) != 1 ||
           CARDi_WriteAndVerifyBackup(dataOff, data, size, 0, 0, 0) != 1) {
        retry++;
        if (retry > 0) {
            CARD_UnlockBackup(lockID);
            OS_ReleaseLockID(lockID);
            return 1;
        }
    }

    CARD_UnlockBackup(lockID);
    CARD_LockBackup(lockID);

    retry2 = 0;
    newBase = freeVal + need;
    hdrOff2 = newBase + SAVE_CHECKSUM_SIZE;
    dataOff2 = newBase + SAVE_HEADER_SIZE;
    while (CARDi_WriteAndVerifyBackup(newBase, &sum, SAVE_CHECKSUM_SIZE, 0, 0, 0) != 1 ||
           CARDi_WriteAndVerifyBackup(hdrOff2, gSaveMagic, SAVE_MAGIC_SIZE, 0, 0, 0) != 1 ||
           CARDi_WriteAndVerifyBackup(dataOff2, data, size, 0, 0, 0) != 1) {
        retry2++;
        if (retry2 > 0) {
            CARD_UnlockBackup(lockID);
            OS_ReleaseLockID(lockID);
            return 1;
        }
    }

    CARD_UnlockBackup(lockID);
    OS_ReleaseLockID(lockID);
    return 0;
}

/* SaveData::ReadDataFromCart(char* buf, u32 len, u32 slot) -- static.
 *
 * Reads a block from the cart's backup memory, checking an 8-byte magic and a
 * 16-bit rolling checksum, and falling back to the mirror copy at +half if the
 * primary fails either check. Three-valued: 0 read good, 2 no valid data on the
 * cart at all, 1 read failed.
 */
int SaveData::ReadDataFromCart(char* buf, u32 len, u32 slot)
{
    u16 sum;
    int lock;
    u32 half;
    int ok;
    u16 crc;
    u8 magic[SAVE_MAGIC_SIZE];
    int retry;
    u32 a2;
    u32 a10;
    u32 off;
    u32 off2;
    u32 b2;
    int retry2;
    u32 b10;
    int i;
    u32 j;
    const u8* pd;
    const u8* pm;

    crc = 0;
    if (Link_GetMode() == LINK_MODE_CHILD)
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
    retry = 0;
    a2 = off + SAVE_CHECKSUM_SIZE;
    a10 = off + SAVE_HEADER_SIZE;
    while (CARDi_ReadBackup(off, &crc, SAVE_CHECKSUM_SIZE, 0, 0, 0) != 1 || CARDi_ReadBackup(a2, magic, SAVE_MAGIC_SIZE, 0, 0, 0) != 1 ||
           CARDi_ReadBackup(a10, buf, len, 0, 0, 0) != 1) {
        retry++;
        if (retry > 0)
            break;
    }
    CARD_UnlockBackup(lock);
    if (retry <= 0) {
        ok = 1;
        pd = gSaveMagic;
        pm = magic;
        for (i = 0; i < SAVE_MAGIC_SIZE; i++, pd++, pm++) {
            if (*pm != *pd) {
                ok = 0;
                break;
            }
        }
        if (ok == 1) {
            sum = 0;
            pd = gSaveMagic;
            for (i = 0; i < SAVE_MAGIC_SIZE; i++, pd++)
                sum = sum + *pd;
            for (j = 0; j < len; j++) {
                sum = (u16)(((sum << 1) & SAVE_SUM_SHIFT_MASK) |
                            ((sum >> 15) & 1)) ^
                      ((u8)buf[j] & SAVE_BYTE_MASK);
            }
            if (sum == crc) {
                OS_ReleaseLockID(lock);
                return 0;
            }
        }
    }
    CARD_LockBackup(lock);
    retry2 = 0;
    off2 = half + off;
    b2 = off2 + SAVE_CHECKSUM_SIZE;
    b10 = off2 + SAVE_HEADER_SIZE;
    while (CARDi_ReadBackup(off2, &crc, SAVE_CHECKSUM_SIZE, 0, 0, 0) != 1 ||
           CARDi_ReadBackup(b2, magic, SAVE_MAGIC_SIZE, 0, 0, 0) != 1 ||
           CARDi_ReadBackup(b10, buf, len, 0, 0, 0) != 1) {
        retry2++;
        if (retry2 > 0) {
            CARD_UnlockBackup(lock);
            OS_ReleaseLockID(lock);
            return 1;
        }
    }
    CARD_UnlockBackup(lock);
    OS_ReleaseLockID(lock);
    pd = gSaveMagic;
    pm = magic;
    for (i = 0; i < SAVE_MAGIC_SIZE; i++, pd++, pm++) {
        if (*pm != *pd)
            return (ok == 1) ? 1 : 2; // 1 when ok == 1, otherwise 2
    }
    sum = 0;
    pm = magic;
    for (i = 0; i < SAVE_MAGIC_SIZE; i++, pm++)
        sum = sum + *pm;
    for (j = 0; j < len; j++) {
        sum = (u16)(((sum << 1) & SAVE_SUM_SHIFT_MASK) |
                    ((sum >> 15) & 1)) ^
              ((u8)buf[j] & SAVE_BYTE_MASK);
    }
    if (sum == crc)
        return 0;
    return 1;
}
