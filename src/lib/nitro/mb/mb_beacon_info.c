#include "base_types.h"
#include "nitro/mb/mb_internal_views.h"
#include "nitro/mi/mi_memory_ops.h"
#include "nitro/fs/fs_file_handle.h"
#include "nitro/mb/mb_shared.h"
#include "nitro/wm/wm_functions.h"

#define MB_SEQ_MASK        0xff
#define MB_BEACON_NOP      6
#define MB_DATA_ATTR_VOLATILE 2
#define MB_CHILD_FLAG(i)   (2 << (i))
#define MB_MEMBER_HI_NIBBLE 0xf0

#define MB_GAME_INFO_SIZE        0x4b8
#define MB_ICON_CHAR_SIZE        0x200
#define MB_ICON_PLTT_SIZE        0x20
#define MB_ICON_SIZE             (MB_ICON_CHAR_SIZE + MB_ICON_PLTT_SIZE)
#define MB_MAX_CHILDREN          15
#define MB_FIXED_SEND_SIZE       0x358
#define MB_FIXED_FRAGMENT_SIZE   0x62
#define MB_FIXED_FRAGMENTS_WITH_ICON 9
#define MB_FIXED_FRAGMENTS_NO_ICON   4
#define MB_BEACON_SUM_SIZE       0x68
#define MB_BEACON_SIZE           0x70
#define MB_VOLAT_MEMBERS_PER_BEACON 4
#define MB_BEACON_INIT_FIXED     2
#define MB_BEACON_SEND_FIXED     3
#define MB_BEACON_INIT_VOLAT     4
#define MB_BEACON_SEND_VOLAT     5

extern u16 MBi_GetGgidLow(void);
extern u16 MBi_GetGgidHigh(void);
extern u16 MBi_GetTgid(void);
extern u8 MBi_GetAttribute(void);

typedef struct MbBeaconSendStatus {
    MBGameInfo* game_info_list_top;
    MBGameInfo* now_game_infop;
    u8* srcp;
    u8 state;
    u8 seqNoFixed;
    u8 seqNoVolat;
    u8 fragment_no;
    u8 fragment_max_num;
    u8 beacon_no;
} MbBeaconSendStatus;

typedef struct MbBeacon {
    u32 ggid;
    u8 dataAttr : 2;
    u8 fileNo : 6;
    u8 seqNoFixed;
    u8 seqNoVolat;
    u8 beacon_no;
    union {
        struct {
            u16 sum;
            u8 fragment_no;
            u8 fragment_max_num;
            u8 size;
            u8 rsv;
            u8 data[0x62];
        } fixed;
        struct {
            u16 sum;
            u8 nowPlayerNum;
            u8 pad;
            u16 nowPlayerFlag;
            u16 changePlayerFlag;
            u8 member[4][0x16];
        } volat;
    } data;
} MbBeacon;

typedef char MbBeaconSizeMustBe0x70[sizeof(MbBeacon) == 0x70 ? 1 : -1];

extern MbBeaconSendStatus mbss;

extern MbBeacon bsendBuf;

void MBi_MakeGameInfo(char* dst, MBGameRegistry* src, const void* parent);
int MBi_ReadIconInfo(const char* file_pathp, char* iconp, int char_flag);
void MB_UpdateGameInfoMember(char* self, void* src, unsigned int flags, int s);
int mb_strlen(const u16* str);
void MB_AddGameInfo(MBGameInfo* n);
void MB_InitSendGameInfoStatus(void);
void MBi_ClearSendStatus(void);
void MB_SendGameInfoBeacon(void);
int MBi_ReadyBeaconSendStatus(void);
void MBi_InitSendFixedBeacon(void);
void MBi_SendFixedBeacon(void);
void MBi_InitSendVolatBeacon(void);
void MBi_SendVolatBeacon(void);

void MBi_MakeGameInfo(char* dst, MBGameRegistry* src, const void* parent)
{
    MBGameInfo* info = (MBGameInfo*)dst;
    volatile unsigned short zero;
    volatile int z;
    zero = 0;
    MI_CpuFill16(dst, zero, MB_GAME_INFO_SIZE);
    info->dataAttr = 0;
    if (MBi_ReadIconInfo(src->iconCharPathp, dst, 1) == 0
        | MBi_ReadIconInfo(src->iconPalettePathp, dst, 0) == 0) {
        info->dataAttr = 1;
        z = 0;
        MI_CpuFillFast(dst, z, MB_ICON_SIZE);
    }
    info->ggid = src->ggid;
    if (parent) {
        MI_CpuCopy16(parent, &info->fixed.parent, sizeof(MBUserInfo));
    }
    info->fixed.maxPlayerNum = src->maxPlayerNum;
    MI_CpuCopy16(src->gameNamep, info->fixed.gameName, (unsigned)(mb_strlen(src->gameNamep) << 17) >> 16);
    MI_CpuCopy16(
            src->gameIntroductionp,
            info->fixed.gameIntroduction,
            (unsigned)(mb_strlen(src->gameIntroductionp) << 17) >> 16
    );
    info->volat.nowPlayerNum = 1;
    info->volat.nowPlayerFlag = 1;
    info->volat.broadcastedPlayerFlag = 1;
}

int MBi_ReadIconInfo(const char* file_pathp, char* iconp, int char_flag)
{
    FSFile file_ptr;
    int size_value;
    int parameter;

    size_value = char_flag ? MB_ICON_CHAR_SIZE : MB_ICON_PLTT_SIZE;
    if (char_flag)
        iconp += MB_ICON_PLTT_SIZE;

    if (file_pathp == 0)
        return 0;

    FS_InitFile(&file_ptr);

    if (FS_OpenFile(&file_ptr, file_pathp) == 0)
        return 0;

    parameter = FS_GetLength(&file_ptr);
    if (size_value != parameter) {
        FS_CloseFile(&file_ptr);
        return 0;
    }

    FS_ReadFile(&file_ptr, iconp, size_value);
    FS_CloseFile(&file_ptr);
    return 1;
}

void MB_UpdateGameInfoMember(char* self, void* src, unsigned int flags, int s)
{
    MBGameInfo* gameInfo = (MBGameInfo*)self;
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

int mb_strlen(const u16* str)
{
    int count = 0;

    while (*str++ != 0) {
        count++;
    }
    return count;
}

void MB_AddGameInfo(MBGameInfo* n)
{
    MBGameInfo* p = mbss.game_info_list_top;
    if (p == 0) {
        mbss.game_info_list_top = n;
    } else {
        while (p->nextp != 0) {
            p = p->nextp;
        }
        p->nextp = n;
    }
    n->nextp = 0;
}

void MB_InitSendGameInfoStatus(void)
{
    mbss.game_info_list_top = 0;
    mbss.now_game_infop = 0;
    mbss.state = 1;
    MBi_ClearSendStatus();
}

void MBi_ClearSendStatus(void)
{
    mbss.seqNoFixed = 0;
    mbss.seqNoVolat = 0;
    mbss.fragment_no = 0;
    mbss.fragment_max_num = 0;
    mbss.beacon_no = 0;
}

void MB_SendGameInfoBeacon(void)
{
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

int MBi_ReadyBeaconSendStatus(void)
{
    MBGameInfo* sel = mbss.game_info_list_top;
    MBGameInfo* p;
    MBGameInfo* res;

    if (sel == 0)
        return 0;

    p = mbss.now_game_infop;
    if (p == 0 || (p = p->nextp) == 0)
        res = sel;
    else
        res = p;
    mbss.now_game_infop = res;

    MBi_ClearSendStatus();
    mbss.seqNoVolat = mbss.now_game_infop->seqNoVolat;
    mbss.state = MB_BEACON_INIT_FIXED;
    return 1;
}

void MBi_InitSendFixedBeacon(void)
{
    MBGameInfo* p;
    if (mbss.state != MB_BEACON_INIT_FIXED)
        return;
    p = mbss.now_game_infop;
    if (p->dataAttr == 0) {
        mbss.fragment_max_num = MB_FIXED_FRAGMENTS_WITH_ICON;
        mbss.srcp = (u8*)p;
    } else {
        mbss.fragment_max_num = MB_FIXED_FRAGMENTS_NO_ICON;
        mbss.srcp = (u8*)&p->fixed.parent;
    }
    mbss.state = MB_BEACON_SEND_FIXED;
}

void MBi_SendFixedBeacon(void)
{
    volatile u16 v;

    {
        u8* p = (u8*)mbss.now_game_infop;
        u8* cur = mbss.srcp;
        unsigned lim = (unsigned)p + MB_FIXED_SEND_SIZE;
        unsigned nxt = (unsigned)cur + MB_FIXED_FRAGMENT_SIZE;
        if (nxt <= lim) {
            bsendBuf.data.fixed.size = MB_FIXED_FRAGMENT_SIZE;
        } else {
            bsendBuf.data.fixed.size = (u8)(lim - (unsigned)cur);
            v = 0;
            MI_CpuFill16(
                    bsendBuf.data.fixed.data + bsendBuf.data.fixed.size,
                    v,
                    MB_FIXED_FRAGMENT_SIZE - bsendBuf.data.fixed.size
            );
        }
    }
    MI_CpuCopy16(mbss.srcp, bsendBuf.data.fixed.data, bsendBuf.data.fixed.size);

    bsendBuf.data.fixed.fragment_no = mbss.fragment_no;
    bsendBuf.data.fixed.fragment_max_num = mbss.fragment_max_num;
    bsendBuf.dataAttr = mbss.now_game_infop->dataAttr;
    bsendBuf.seqNoFixed = mbss.now_game_infop->seqNoFixed;
    bsendBuf.seqNoVolat = mbss.seqNoVolat;
    bsendBuf.ggid = mbss.now_game_infop->ggid;
    bsendBuf.fileNo = mbss.now_game_infop->fileNo;
    bsendBuf.beacon_no = mbss.beacon_no++;
    bsendBuf.data.fixed.sum = 0;
    bsendBuf.data.fixed.sum = MBi_calc_cksum(&bsendBuf.data.fixed.sum, MB_BEACON_SUM_SIZE);

    if (++mbss.fragment_no < mbss.fragment_max_num)
        mbss.srcp += MB_FIXED_FRAGMENT_SIZE;
    else
        mbss.state = MB_BEACON_INIT_VOLAT;

    WM_SetGameInfo(
            0,
            (u16*)&bsendBuf,
            MB_BEACON_SIZE,
            MBi_GetGgidLow(),
            MBi_GetGgidHigh(),
            MBi_GetTgid(),
            (u8)(MBi_GetAttribute() | WM_ATTR_FLAG_MB)
    );
}

void MBi_InitSendVolatBeacon(void)
{
    mbss.now_game_infop->volat.broadcastedPlayerFlag = 1;
    mbss.seqNoVolat = mbss.now_game_infop->seqNoVolat;
    mbss.state = MB_BEACON_SEND_VOLAT;
}

void MBi_SendVolatBeacon(void)
{
    MBGameInfo* ptr;
    volatile u16 zero;
    u16 mask;
    int i;
    u32 count;
    u8* dst;
    u16 a;
    u16 b;
    u16 c;
    u8 seq;

    if (mbss.seqNoVolat != mbss.now_game_infop->seqNoVolat) {
        MBi_InitSendVolatBeacon();
    }

    ptr = mbss.now_game_infop;
    bsendBuf.dataAttr = MB_DATA_ATTR_VOLATILE;
    bsendBuf.seqNoFixed = ptr->seqNoFixed;
    bsendBuf.seqNoVolat = mbss.seqNoVolat;
    bsendBuf.ggid = ptr->ggid;
    bsendBuf.fileNo = ptr->fileNo;
    seq = mbss.beacon_no;
    mbss.beacon_no = seq + 1;
    bsendBuf.beacon_no = seq;
    bsendBuf.data.volat.nowPlayerNum = ptr->volat.nowPlayerNum;
    bsendBuf.data.volat.nowPlayerFlag = ptr->volat.nowPlayerFlag;
    bsendBuf.data.volat.changePlayerFlag = ptr->volat.changePlayerFlag;

    zero = 0;
    MI_CpuFill16(bsendBuf.data.volat.member, zero, MB_VOLAT_MEMBERS_PER_BEACON * sizeof(MBUserInfo));

    ptr = mbss.now_game_infop;
    mask = ptr->volat.broadcastedPlayerFlag ^ ptr->volat.nowPlayerFlag;
    count = 0;
    dst = bsendBuf.data.volat.member[0];
    for (i = 0; i < MB_MAX_CHILDREN; i++) {
        if (mask & MB_CHILD_FLAG(i)) {
            MI_CpuCopy16(&mbss.now_game_infop->volat.member[i], dst, sizeof(MBUserInfo));
            count++;
            dst += sizeof(MBUserInfo);
            mbss.now_game_infop->volat.broadcastedPlayerFlag |= MB_CHILD_FLAG(i);
            if (count == MB_VOLAT_MEMBERS_PER_BEACON) {
                break;
            }
        }
    }

    if (count < MB_VOLAT_MEMBERS_PER_BEACON) {
        bsendBuf.data.volat.member[count][0] &= ~MB_MEMBER_HI_NIBBLE;
    }

    bsendBuf.data.volat.sum = 0;
    bsendBuf.data.volat.sum = MBi_calc_cksum(&bsendBuf.data.volat.sum, MB_BEACON_SUM_SIZE);

    ptr = mbss.now_game_infop;
    if (ptr->volat.broadcastedPlayerFlag == ptr->volat.nowPlayerFlag) {
        mbss.state = 1;
    }

    a = MBi_GetGgidLow();
    b = MBi_GetGgidHigh();
    c = MBi_GetTgid();
    WM_SetGameInfo(0, (u16*)&bsendBuf, MB_BEACON_SIZE, a, b, c, (u8)(MBi_GetAttribute() | WM_ATTR_FLAG_MB));
}
