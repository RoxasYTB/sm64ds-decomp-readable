/* mb_gameinfo.c: the NitroSDK multiboot parent's game records and the
 * beacon that advertises them. A game record (MBGameInfo, 0x4b8 bytes) is
 * built from the game's registry entry (MBi_MakeGameInfo) and chained on
 * the send status's list (MB_AddGameInfo). Each BEACON_SENT event runs the
 * send state machine (MB_SendGameInfoBeacon). For the current record it
 * sends the fixed part in 0x62-byte pieces (MBi_InitSendFixedBeacon,
 * MBi_SendFixedBeacon), then the volatile part, which is the player count,
 * the player flags and up to four child records per beacon
 * (MBi_InitSendVolatBeacon, MBi_SendVolatBeacon). Then it moves to the
 * next record (MBi_ReadyBeaconSendStatus).
 *
 * Why these thirteen functions are one file:
 * - NitroSDK's mb_gameinfo.c (ntrtwl's copy; Pokemon D/P's agrees) defines
 *   its parent-side functions as MBi_MakeGameInfo, MBi_ReadIconInfo,
 *   MB_UpdateGameInfoMember, mystrlen, MB_AddGameInfo, MB_DeleteGameInfo,
 *   MB_InitSendGameInfoStatus, MBi_ClearSendStatus, MB_SendGameInfoBeacon,
 *   MBi_ReadyBeaconSendStatus, MBi_InitSendFixedBeacon,
 *   MBi_SendFixedBeacon, MBi_InitSendVolatBeacon, MBi_SendVolatBeacon.
 *   mwccarm emits .text in reverse source order, and this file's run is
 *   that list, less MB_DeleteGameInfo, from MBi_SendVolatBeacon up to
 *   MBi_MakeGameInfo, read top to bottom. This file keeps the source order.
 *   Lego Star Wars II's symbols.txt has the same thirteen names in the
 *   same order.
 * - The send status mbss and the beacon buffer bsendBuf
 *   are used by these functions and by no other code.
 * - Bottom edge: MBi_BlockHeaderEnd (mb_common.c: cache flush, then
 *   MBi_SendMP) is not game record code. The SDK file's other functions (MB_DeleteGameInfo and the
 *   child's beacon-receive side) are not in this ROM, nor in Lego Star
 *   Wars II's: nothing calls them, so they were dead-stripped. Top edge:
 *   arm9/MB_WmBase begins.
 *
 * This SDK is older than ntrtwl's, so its record is 8 bytes shorter
 * (no userVolatData) and has no send-volat callback. MB_SendGameInfoBeacon
 * and the two send steps take no ggid/tgid/attribute; the send steps fetch
 * them themselves. The field names follow the SDK's MBGameInfo,
 * MbBeaconSendStatus and MbBeacon. The reference places a few of them
 * differently, and where it does, the existing names are kept.
 */
#include "types.h"
#include "private/mb_views.h"
#include "nitro/mi/memory.h"
#include "nitro/fs/file.h"
#include "private/mb_common.h"
#include "nitro/wm/wm_api.h"

#define MB_SEQ_MASK        0xff /* the player count wraps at 8 bits */
#define MB_BEACON_NOP      6    /* beacon send state that does nothing */
#define MB_DATA_ATTR_VOLATILE 2 /* dataAttr value: the beacon carries volatile data */
#define MB_CHILD_FLAG(i)   (2 << (i)) /* playerFlag bit of child i: bit 0 is the parent */
#define MB_MEMBER_HI_NIBBLE 0xf0


#define MB_GAME_INFO_SIZE        0x4b8 /* sizeof(MBGameInfo): icon, fixed part and member list */
#define MB_ICON_CHAR_SIZE        0x200 /* the icon's character data */
#define MB_ICON_PLTT_SIZE        0x20  /* the icon's 16-colour palette */
#define MB_ICON_SIZE             (MB_ICON_CHAR_SIZE + MB_ICON_PLTT_SIZE)
#define MB_MAX_CHILDREN          15    /* the member records of a game info: one per child aid */
#define MB_FIXED_SEND_SIZE       0x358 /* the bytes of the record the fixed beacons carry, icon included */
#define MB_FIXED_FRAGMENT_SIZE   0x62  /* the bytes of the record one fixed beacon carries */
#define MB_FIXED_FRAGMENTS_WITH_ICON 9 /* the fixed part takes this many beacons, icon included */
#define MB_FIXED_FRAGMENTS_NO_ICON   4 /* ...and this many when the icon is left out (dataAttr set) */
#define MB_BEACON_SUM_SIZE       0x68  /* the bytes of a beacon the checksum covers */
#define MB_BEACON_SIZE           0x70  /* the game info WM_SetGameInfo broadcasts */
#define MB_VOLAT_MEMBERS_PER_BEACON 4  /* member records one volatile beacon carries */
/* the beacon send state (mbss.state): 0 and 1 wait for the send status, 6 does nothing */
#define MB_BEACON_INIT_FIXED     2
#define MB_BEACON_SEND_FIXED     3
#define MB_BEACON_INIT_VOLAT     4
#define MB_BEACON_SEND_VOLAT     5

/* local extern: MI_Memory.c's asm fills and copies; no header declares them. */
extern u16 MBi_GetGgidLow(void);
extern u16 MBi_GetGgidHigh(void);
extern u16 MBi_GetTgid(void);
extern u8 MBi_GetAttribute(void);

typedef struct MbBeaconSendStatus {
    MBGameInfo *gameInfoListTop; /* 0x00 */
    MBGameInfo *nowGameInfop;    /* 0x04 */
    u8 *srcp;                    /* 0x08 -- next fixed-part piece */
    u8 state;                    /* 0x0c */
    u8 seqNoFixed;               /* 0x0d */
    u8 seqNoVolat;               /* 0x0e -- latched from the record */
    u8 fragmentNo;               /* 0x0f */
    u8 fragmentMaxNum;           /* 0x10 */
    u8 beaconNo;                 /* 0x11 */
} MbBeaconSendStatus;

typedef struct MbBeacon {
    u32 ggid;        /* 0x00 */
    u8 dataAttr : 2; /* 0x04 -- 2: volatile data */
    u8 fileNo : 6;   /* 0x04 */
    u8 seqNoFixed;   /* 0x05 */
    u8 seqNoVolat;   /* 0x06 */
    u8 beaconNo;     /* 0x07 */
    union {
        struct {
            u16 sum;           /* 0x08 */
            u8 fragmentNo;     /* 0x0a */
            u8 fragmentMaxNum; /* 0x0b */
            u8 size;           /* 0x0c */
            u8 rsv;            /* 0x0d */
            u8 data[0x62];     /* 0x0e */
        } fixed;
        struct {
            u16 sum;         /* 0x08 */
            u8 nowPlayerNum; /* 0x0a */
            u8 pad;
            u16 nowPlayerFlag;    /* 0x0c */
            u16 changePlayerFlag; /* 0x0e */
            u8 member[4][0x16];   /* 0x10 */
        } volat;
    } data;
} MbBeacon;

typedef char MbBeacon_size_must_be_0x70[sizeof(MbBeacon) == 0x70 ? 1 : -1];

extern MbBeaconSendStatus mbss;
/* bsendBuf must be the struct object itself: reached through a cast
 * (or a local pointer) the beacon stores reorder. */
extern MbBeacon bsendBuf;

void MBi_MakeGameInfo(char *dst, MBGameRegistry *src, const void *parent);
int MBi_ReadIconInfo(const char *filePathp, char *iconp, int char_flag);
void MB_UpdateGameInfoMember(char *self, void *src, unsigned int flags, int s);
int mystrlen(const u16 *str);
void MB_AddGameInfo(MBGameInfo *n);
void MB_InitSendGameInfoStatus(void);
void MBi_ClearSendStatus(void);
void MB_SendGameInfoBeacon(void);
int MBi_ReadyBeaconSendStatus(void);
void MBi_InitSendFixedBeacon(void);
void MBi_SendFixedBeacon(void);
void MBi_InitSendVolatBeacon(void);
void MBi_SendVolatBeacon(void);

/* NitroSDK MBi_MakeGameInfo(gameInfo, mbGameList, parent): build the game
 * record a parent beacons from the game's registry entry. MB_RegisterFile
 * builds it into each registered file's slot of the mbc work
 * block, with mbc + 0x1300 as the parent's user record.
 * MBi_ReadIconInfo reads the icon's 0x20-byte palette and 0x200-byte
 * character data from the two path names. One argument differs from newer
 * SDKs, which copy the introduction as sizeof(gameIntroduction): here it
 * is sized by mystrlen, like the game name. */
void MBi_MakeGameInfo(char *dst, MBGameRegistry *src, const void *parent) {
    MBGameInfo *info = (MBGameInfo *)dst;
    volatile unsigned short tmp;
    volatile int z;
    tmp = 0;
    MI_CpuFill16(dst, tmp, MB_GAME_INFO_SIZE);
    info->dataAttr = 0;
    if (MBi_ReadIconInfo(src->iconCharPathp, dst, 1) == 0 |
        MBi_ReadIconInfo(src->iconPalettePathp, dst, 0) == 0) {
        info->dataAttr = 1;
        z = 0;
        MI_CpuFillFast(dst, z, MB_ICON_SIZE);
    }
    info->ggid = src->ggid;
    if (parent) {
        MI_CpuCopy16(parent, &info->fixed.parent, sizeof(MBUserInfo));
    }
    info->fixed.maxPlayerNum = src->maxPlayerNum;
    MI_CpuCopy16(src->gameNamep, info->fixed.gameName,
                 (unsigned)(mystrlen(src->gameNamep) << 17) >> 16);
    MI_CpuCopy16(src->gameIntroductionp, info->fixed.gameIntroduction,
                 (unsigned)(mystrlen(src->gameIntroductionp) << 17) >> 16);
    info->volat.nowPlayerNum = 1;
    info->volat.nowPlayerFlag = 1;
    info->volat.broadcastedPlayerFlag = 1;
}

/* NitroSDK MBi_ReadIconInfo: read one icon file into a game record. With
 * char_flag set it reads 0x200 bytes of character data to iconp + 0x20,
 * otherwise 0x20 bytes of palette to iconp. It fails (0) on a null path, a
 * failed open, or a file whose FS_GetLength is not exactly that size. Newer SDKs open with
 * FS_OpenFileEx(file, path, FS_FILEMODE_R); this one takes the
 * two-argument open FS_OpenFile. */
int MBi_ReadIconInfo(const char *filePathp, char *iconp, int char_flag) {
    FSFile file;
    int sz;
    int param;

    sz = char_flag ? MB_ICON_CHAR_SIZE : MB_ICON_PLTT_SIZE;
    if (char_flag)
        iconp += MB_ICON_PLTT_SIZE;

    if (filePathp == 0)
        return 0;

    FS_InitFile(&file);

    if (FS_OpenFile(&file, filePathp) == 0)
        return 0;

    param = FS_GetLength(&file);
    if (sz != param) {
        FS_CloseFile(&file);
        return 0;
    }

    FS_ReadFile(&file, iconp, sz);
    FS_CloseFile(&file);
    return 1;
}

/* NitroSDK MB_UpdateGameInfoMember(gameInfo, member, nowPlayerFlag,
 * changePlayerFlag): copy the fifteen child MBUserInfo records (0x14a bytes
 * in all) into the record's volatile part, count the children in
 * nowPlayerFlag (bits 1..15) plus the parent into nowPlayerNum, store the
 * flags with the parent's bit 0 set, and bump seqNoVolat so the beacon
 * sends the volatile part again. MBi_CommParentCallback calls it for each
 * registered file whose entries changed. */
void MB_UpdateGameInfoMember(char *self, void *src, unsigned int flags, int s) {
    MBGameInfo *gameInfo = (MBGameInfo *)self;
    int i;
    int cnt;
    cnt = 1;
    MI_CpuCopy16(src, gameInfo->volat.member, MB_MAX_CHILDREN * sizeof(MBUserInfo));
    for (i = 0; i < MB_MAX_CHILDREN; i++) {
        if (flags & MB_CHILD_FLAG(i))
            cnt = (cnt + 1) & MB_SEQ_MASK;
    }
    gameInfo->volat.nowPlayerNum = (unsigned char)cnt;
    gameInfo->volat.nowPlayerFlag = (short)(flags | 1);
    gameInfo->volat.changePlayerFlag = (short)s;
    gameInfo->seqNoVolat += 1;
}

/* NitroSDK mystrlen: length of a NUL-terminated u16 string, in characters.
 * MBi_MakeGameInfo sizes the game name and introduction with it. */
int mystrlen(const u16 *str) {
    int count = 0;

    while (*str++ != 0) {
        count++;
    }
    return count;
}

/* NitroSDK MB_AddGameInfo: append a game record to the beacon list. The new
 * record ends the list. MB_RegisterFile adds each registered file's record
 * this way. */
void MB_AddGameInfo(MBGameInfo *n) {
    MBGameInfo *p = mbss.gameInfoListTop;
    if (p == 0) {
        mbss.gameInfoListTop = n;
    } else {
        while (p->nextp != 0) {
            p = p->nextp;
        }
        p->nextp = n;
    }
    n->nextp = 0;
}

/* NitroSDK MB_InitSendGameInfoStatus: reset the beacon send status. It
 * empties the record list, clears the current record, sets state 1 (pick a
 * record) and clears the send counters. The parent setup MB_StartParent
 * calls it after it clears the file table.
 *
 * Later SDKs have one more statement, `sSendVolatCallback = NULL;`. It
 * clears the hook that MB_SetSendVolatCallback installs. This SDK has no
 * such hook, because its MBi_SendVolatBeacon calls no callback, so there is
 * nothing to clear. */
void MB_InitSendGameInfoStatus(void) {
    mbss.gameInfoListTop = 0;
    mbss.nowGameInfop = 0;
    mbss.state = 1;
    MBi_ClearSendStatus();
}

/* NitroSDK MBi_ClearSendStatus: clear the per-record send counters, bytes
 * 0xd..0x11 of the send status. Called when MBi_ReadyBeaconSendStatus picks the next
 * record and from MB_InitSendGameInfoStatus. */
void MBi_ClearSendStatus(void) {
    mbss.seqNoFixed = 0;
    mbss.seqNoVolat = 0;
    mbss.fragmentNo = 0;
    mbss.fragmentMaxNum = 0;
    mbss.beaconNo = 0;
}

/* NitroSDK MB_SendGameInfoBeacon: run the beacon send state machine until
 * a step sets a beacon or there is nothing to send. Newer SDKs pass ggid,
 * tgid and attr down to the two send steps. In this one MBi_SendFixedBeacon
 * and MBi_SendVolatBeacon fetch them themselves, so the function takes no
 * parameters. The parent's event handler MBi_CommParentCallback calls it
 * on each BEACON_SENT (0x1c). */
void MB_SendGameInfoBeacon(void) {
    for (;;) {
        switch (mbss.state) {
        case 0:
        case 1:
            if (MBi_ReadyBeaconSendStatus() != 0)
                break;
            return;
        case MB_BEACON_INIT_FIXED:
            MBi_InitSendFixedBeacon();
            break;
        case MB_BEACON_SEND_FIXED:
            MBi_SendFixedBeacon();
            return;
        case MB_BEACON_INIT_VOLAT:
            MBi_InitSendVolatBeacon();
            break;
        case MB_BEACON_SEND_VOLAT:
            MBi_SendVolatBeacon();
            return;
        case MB_BEACON_NOP:
            break;
        }
    }
}

/* Pick the next record to advertise: the one after the current record, or
 * the list's first when there is no current record or it is the last.
 * Then latch its seqNoVolat and move to state 2. Returns 0 with an empty
 * list.
 *
 * NitroSDK MBi_ReadyBeaconSendStatus as it was before Rev 1.42
 * (11/18/2005, "fix MBi_ReadyBeaconSendStatus()"). That revision added the
 * empty-list WM_SetGameInfo(NULL, bsendBuff, sizeof(MbBeacon),
 * MBi_GetGgid(), MBi_GetTgid(), WM_ATTR_FLAG_CS) that ntrtwl, Pokemon D/P
 * and HeartGold carry; this one only returns 0. Rev 1.13 (09/2004) already
 * latched seqNoVolat here, as this body does. Formerly MBi_ReadyBeaconSendStatus.
 *
 * The fallback is written as the `||` arm of an if/else. Both failed tests
 * then reach `res = sel`, a two-predecessor block that mwccarm will not
 * predicate, and once `res` and `sel` share r1 that copy is gone, leaving
 * the ROM's `beq` over a lone `mov r1, r0`. A plain `if (q != 0) sel = q;`
 * predicates into `movne` instead (notes/mwccarm-codegen.md 6u). */
int MBi_ReadyBeaconSendStatus(void) {
    MBGameInfo *sel = mbss.gameInfoListTop;
    MBGameInfo *p;
    MBGameInfo *res;

    if (sel == 0)
        return 0;

    p = mbss.nowGameInfop;
    if (p == 0 || (p = p->nextp) == 0)
        res = sel;
    else
        res = p;
    mbss.nowGameInfop = res;

    MBi_ClearSendStatus();
    mbss.seqNoVolat = mbss.nowGameInfop->seqNoVolat;
    mbss.state = MB_BEACON_INIT_FIXED;
    return 1;
}

/* NitroSDK MBi_InitSendFixedBeacon, beacon send state 2: set up the fixed
 * part of the current record. With dataAttr zero the send starts at the
 * record's first byte and takes 9 beacons. Otherwise it starts past the
 * 0x220-byte icon and takes 4. Each beacon carries 0x62 bytes
 * (MBi_SendFixedBeacon). Then go to state 3. */
void MBi_InitSendFixedBeacon(void) {
    MBGameInfo *p;
    if (mbss.state != MB_BEACON_INIT_FIXED)
        return;
    p = mbss.nowGameInfop;
    if (p->dataAttr == 0) {
        mbss.fragmentMaxNum = MB_FIXED_FRAGMENTS_WITH_ICON;
        mbss.srcp = (u8 *)p;
    } else {
        mbss.fragmentMaxNum = MB_FIXED_FRAGMENTS_NO_ICON;
        mbss.srcp = (u8 *)&p->fixed.parent;
    }
    mbss.state = MB_BEACON_SEND_FIXED;
}

/* NitroSDK MBi_SendFixedBeacon, beacon send state 3: copy the next 0x62-byte
 * piece of the record's fixed part into the beacon, zero-filling a short
 * last piece, stamp the record's attributes and the checksum, and set the
 * beacon. After the last piece go to state 4. Newer SDKs take ggid, tgid
 * and attr as parameters. This one reads them itself (MBi_GetGgidLow,
 * MBi_GetGgidHigh, MBi_GetTgid, MBi_GetAttribute). */
void MBi_SendFixedBeacon(void) {
    volatile u16 v;

    {
        u8 *p = (u8 *)mbss.nowGameInfop;
        u8 *cur = mbss.srcp;
        unsigned lim = (unsigned)p + MB_FIXED_SEND_SIZE;
        unsigned nxt = (unsigned)cur + MB_FIXED_FRAGMENT_SIZE;
        if (nxt <= lim) {
            bsendBuf.data.fixed.size = MB_FIXED_FRAGMENT_SIZE;
        } else {
            bsendBuf.data.fixed.size = (u8)(lim - (unsigned)cur);
            v = 0;
            MI_CpuFill16(bsendBuf.data.fixed.data + bsendBuf.data.fixed.size, v,
                         MB_FIXED_FRAGMENT_SIZE - bsendBuf.data.fixed.size);
        }
    }
    MI_CpuCopy16(mbss.srcp, bsendBuf.data.fixed.data, bsendBuf.data.fixed.size);

    bsendBuf.data.fixed.fragmentNo = mbss.fragmentNo;
    bsendBuf.data.fixed.fragmentMaxNum = mbss.fragmentMaxNum;
    bsendBuf.dataAttr = mbss.nowGameInfop->dataAttr;
    bsendBuf.seqNoFixed = mbss.nowGameInfop->seqNoFixed;
    bsendBuf.seqNoVolat = mbss.seqNoVolat;
    bsendBuf.ggid = mbss.nowGameInfop->ggid;
    bsendBuf.fileNo = mbss.nowGameInfop->fileNo;
    bsendBuf.beaconNo = mbss.beaconNo++;
    bsendBuf.data.fixed.sum = 0;
    bsendBuf.data.fixed.sum = MBi_calc_cksum(&bsendBuf.data.fixed.sum, MB_BEACON_SUM_SIZE);

    if (++mbss.fragmentNo < mbss.fragmentMaxNum)
        mbss.srcp += MB_FIXED_FRAGMENT_SIZE;
    else
        mbss.state = MB_BEACON_INIT_VOLAT;

    WM_SetGameInfo(0, (u16 *)&bsendBuf, MB_BEACON_SIZE, MBi_GetGgidLow(), MBi_GetGgidHigh(), MBi_GetTgid(),
                   (u8)(MBi_GetAttribute() | WM_ATTR_FLAG_MB));
}

/* NitroSDK MBi_InitSendVolatBeacon, beacon send state 4: start the volatile
 * part of the current record. Mark the parent's bit in its
 * broadcastedPlayerFlag, latch its seqNoVolat into the send status, and go
 * to state 5. The state loop calls it, and MBi_SendVolatBeacon calls it again
 * when that latched copy goes stale. */
void MBi_InitSendVolatBeacon(void) {
    mbss.nowGameInfop->volat.broadcastedPlayerFlag = 1;
    mbss.seqNoVolat = mbss.nowGameInfop->seqNoVolat;
    mbss.state = MB_BEACON_SEND_VOLAT;
}

/* NitroSDK MBi_SendVolatBeacon, beacon send state 5: fill the beacon with
 * the record's volatile part (player count, player flags and up to four
 * child records not yet broadcast), checksum it and set it. When every
 * child has been sent, go back to state 1. Statement for statement it is
 * ntrtwl's NitroSDK body, less what this SDK lacks: the send-volat callback
 * before and after, and the eight userVolatData bytes. Like
 * MBi_SendFixedBeacon it fetches ggid, tgid and attribute itself and sets
 * attribute | 2 where ntrtwl's passes them in and sets | 3 (the ENTRY
 * flag, added in Rev 1.41). */
void MBi_SendVolatBeacon(void) {
    MBGameInfo *ptr;
    volatile u16 zero;
    u16 mask;
    int i;
    u32 count;
    u8 *dst;
    u16 a;
    u16 b;
    u16 c;
    u8 seq;

    if (mbss.seqNoVolat != mbss.nowGameInfop->seqNoVolat) {
        MBi_InitSendVolatBeacon();
    }

    ptr = mbss.nowGameInfop;
    bsendBuf.dataAttr = MB_DATA_ATTR_VOLATILE;
    bsendBuf.seqNoFixed = ptr->seqNoFixed;
    bsendBuf.seqNoVolat = mbss.seqNoVolat;
    bsendBuf.ggid = ptr->ggid;
    bsendBuf.fileNo = ptr->fileNo;
    seq = mbss.beaconNo;
    mbss.beaconNo = seq + 1;
    bsendBuf.beaconNo = seq;
    bsendBuf.data.volat.nowPlayerNum = ptr->volat.nowPlayerNum;
    bsendBuf.data.volat.nowPlayerFlag = ptr->volat.nowPlayerFlag;
    bsendBuf.data.volat.changePlayerFlag = ptr->volat.changePlayerFlag;

    zero = 0;
    MI_CpuFill16(bsendBuf.data.volat.member, zero, MB_VOLAT_MEMBERS_PER_BEACON * sizeof(MBUserInfo));

    ptr = mbss.nowGameInfop;
    mask = ptr->volat.broadcastedPlayerFlag ^ ptr->volat.nowPlayerFlag;
    count = 0;
    dst = bsendBuf.data.volat.member[0];
    for (i = 0; i < MB_MAX_CHILDREN; i++) {
        if (mask & MB_CHILD_FLAG(i)) {
            MI_CpuCopy16(&mbss.nowGameInfop->volat.member[i], dst, sizeof(MBUserInfo));
            count++;
            dst += sizeof(MBUserInfo);
            mbss.nowGameInfop->volat.broadcastedPlayerFlag |= MB_CHILD_FLAG(i);
            if (count == MB_VOLAT_MEMBERS_PER_BEACON) {
                break;
            }
        }
    }

    if (count < MB_VOLAT_MEMBERS_PER_BEACON) {
        bsendBuf.data.volat.member[count][0] &= ~MB_MEMBER_HI_NIBBLE; // clears the high nibble of the first byte of the first unused entry
    }

    bsendBuf.data.volat.sum = 0;
    bsendBuf.data.volat.sum = MBi_calc_cksum(&bsendBuf.data.volat.sum, MB_BEACON_SUM_SIZE);

    ptr = mbss.nowGameInfop;
    if (ptr->volat.broadcastedPlayerFlag == ptr->volat.nowPlayerFlag) {
        mbss.state = 1;
    }

    a = MBi_GetGgidLow();
    b = MBi_GetGgidHigh();
    c = MBi_GetTgid();
    WM_SetGameInfo(0, (u16 *)&bsendBuf, MB_BEACON_SIZE, a, b, c,
                   (u8)(MBi_GetAttribute() | WM_ATTR_FLAG_MB));
}
