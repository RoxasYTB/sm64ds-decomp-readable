#include "base_types.h"
#include "nitro/mb/mb_internal_views.h"
#include "nitro/mi/mi_memory_ops.h"
#include "game/player/player_input_log.h"
#include "engine/link/wireless_settings.h"
#include "engine/link/wireless_session.h"
#include "nitro/mb/mb_api.h"
#include "nitro/wm/wm_internal_views.h"
#include "audio/channel_level_meter.h"
#include "engine/heap/memory_api.h"
#include "nitro/fs/fs_internal_views.h"
#include "nitro/fs/fs_archives.h"
#include "nitro/wm/wm_functions.h"
#include "nitro/pad/pad_input.h"
#include "nitro/spi/spi_touch_panel.h"
#include "nitro/os/os_threads.h"
#include "nitro/os/os_ticks.h"
#include "nitro/wm/wm_types.h"
#include "engine/file/file_share_table.h"
#include "nitro/os/os_cache_ops.h"
#include "nitro/os/os_formatted_print.h"
#include "nitro/os/os_cpu_mode.h"
#include "nitro/fs/fs_file_handle.h"
#include "nitro/card/card_rom_read.h"
#include "engine/file/file_share_allocator.h"
#include "nitro/fs/fs_overlays.h"
#include "nitro/wbt/wbt_internal.h"
#include "nitro/hw/io_registers.h"
#include "nitro/os/os_interrupts.h"
#include "nitro/wm/wm_work_area.h"

#define TICK_PRESCALER           64ULL
#define MILLIS_PER_SECOND        1000
#define WFS_TASK_THREAD_PRIORITY 0xf
#define WFS_SEND_ALL_AIDS        0xffff
#define WFS_WAKEUP_CARD_FRAMES   0x3c
#define WFS_PAGE_ALIGN           0x200
#define WFS_PACKET_OVERHEAD      0xe
#define WFS_TABLE_BLOCK_ID       0x20000
#define WFS_NUM_NODES            3
#define WFS_PARENT_PACKET_SIZE   0x200
#define WFS_CHILD_INIT_PACKET_SIZE 0x80
#define WFS_MAX_FILE_SIZE        0x100000
#define WFS_CHILD_BLOCK_INFO_OFFSET 0xc0
#define WFS_BLOCK_INFO_SIZE      0x28
#define WFS_NUM_AIDS             0x10
#define WFS_MSG_OPEN_REQUEST     0
#define WFS_MSG_OPEN_REPLY       1
#define WFS_MSG_RELEASE_REQUEST  2
#define WFS_MSG_RELEASE_REPLY    3
#define LINK_UNUSED_BUFFER_SIZE  0x20
#define LINK_MB_PARENT_MAX_SIZE  0x200
#define LINK_MB_CHILD_MAX_SIZE   0x20
#define LINK_RECORD_SETTINGS     0x12
#define LINK_RECORD_SIZE         0x24
#define LINK_CM_STATE_STARTING   0
#define LINK_CM_STATE_MEASURING  1
#define LINK_CM_STATE_ENDING     2
#define LINK_CM_STATE_IDLE       3
#define LINK_CM_ERR_INIT_FAILED  2
#define LINK_CM_ERR_REFUSED      3
#define LINK_CM_ERR_MEASURE      4
#define LINK_CM_ERR_NO_CHANNEL   9
#define LINK_CM_ERR_BUSY         10
#define LINK_CM_BUSY_RATIO_START 0x65
#define LINK_CM_NEXT_NONE_LEFT   1
#define LINK_CM_NEXT_REFUSED     2
#define LINK_PROFILE_EXCHANGE_STEPS 5
#define LINK_RESYNC_FRAMES       3

#define WFS_ROM_ARCHIVE_NAME_LEN 3
#define LINK_MEASURE_CCA_MODE    3
#define LINK_MEASURE_ED_THRESHOLD 0x11
#define LINK_MEASURE_TIME        0x1e
#define LINK_MAX_CHANNEL         14
#define LINK_MB_PARENT_SIZE      0x1fe
#define LINK_MB_CHILD_SIZE       8
#define LINK_MB_MAX_CHILDREN     3
#define LINK_MB_AIDS_MAX         15
#define LINK_WM_SYSTEM_BUF_SIZE  0x1300
#define LINK_MB_WORK_SIZE        0xB000
#define LINK_MP_SEND_BUF_SIZE    0x220
#define LINK_MP_RECV_BUF_SIZE    0x480
#define LINK_DLP_STEP_MEASURE_CHANNELS 0
#define LINK_DLP_STEP_WAIT_CHANNELS    1
#define LINK_DLP_STEP_START_PARENT     2
#define LINK_DLP_STEP_COLLECT_PROFILES 3
#define LINK_DLP_STEP_WAIT_ACCEPTED    4
#define LINK_DLP_STEP_REQUEST_BOOT     5
#define LINK_DLP_STEP_SHUT_DOWN        6
#define LINK_DLP_STEP_WAIT_RELEASE     7

#define LINK_MAX_PLAYERS         4
#define LINK_MAC_SIZE            6
#define LINK_PROFILE_SIZE        0x16
#define LINK_ALLOC_ALIGN         0x20
#define LINK_PKT_FLAGS           0x0
#define LINK_PKT_PROFILE_INDEX   0x2
#define LINK_PKT_FRAME           0x2
#define LINK_PKT_PROFILE         0x3
#define LINK_PKT_KEYS            0x6
#define LINK_PKT_TOUCH_X         0x8
#define LINK_PKT_TOUCH_Y         0x9
#define LINK_PKT_TOUCH_DOWN      0xa
#define LINK_PKT_INPUT_YAW       0xb
#define LINK_PKT_PLAYER_COUNT    0xd
#define LINK_PKT_LANGUAGE        0xe
#define LINK_PKT_SETTINGS        0xf
#define LINK_SETTINGS_SIZE       0x11
#define WFS_NODE_FREE            0
#define WFS_NODE_LOADING         1
#define WFS_NODE_READY           2
#define WFS_NODE_RELEASING       3
#define WFS_STATE_READY          2
#define WFS_NUM_CACHE_PAGES      3
#define WFS_PAGE_SIZE            0x400
#define WFS_ROM_ALIGN            0x20
#define WFS_ROM_ALIGN_MASK       (WFS_ROM_ALIGN - 1)
#define WFS_NUM_ROM_REGIONS      4
#define LINK_DATA_SHARING_PORT   0xc
#define LINK_AID_BITMAP_ALL      0xf
#define LINK_DATA_SHARING_LENGTH 0x20

static inline int FS_IsBusy(const FSFile *p_file) {
    return (p_file->stat & FS_FILE_STATUS_BUSY) != 0;
}

#define HW_SYSTEM_CLOCK 33514000

#define LINK_STEP_TIMEOUT  300
#define LINK_START_TIMEOUT 1200
#define LINK_WAIT_TIMEOUT  600

typedef struct {
    int start;
    int end;
} Entry;

typedef struct {
    u32 length;
    u8 data[1];
} WFSTableSection;
typedef struct {
    u32 largestFileSize;
    WFSTableSection fat;
} WFSTableBlock;
struct Pair {
    int *f0;
    int f4;
};
typedef struct {
    char stack[0x400];
    OSThread thread;

    OSThreadQueue threadQueue;
} WFSiTask;
typedef struct {
    u32 kind : 4;
    u32 packetSizeHigh : 4;
    u32 length : 24;
    u32 offset;
    u8 packetSizeLow;
} OpenRequest;
typedef struct {
    u32 f0 : 4;
    u32 f4 : 4;
    u32 f8 : 24;
    u32 w1;
    u8 b8;
    u8 b9;
    u8 ba;
    u8 bb;
    s16 hc;
} RawMsg;
typedef char
    WFSParentContext_list_must_be_0xc0[(int)&((WFSParentContext *)0)->list == 0xc0 ? 1 : -1];
typedef char WFSChildContext_recv_pkt_bmp_buf_must_be_0xc70
    [(int)&((WFSChildContext *)0)->recv_pkt_bmp_buf == 0xc70 ? 1 : -1];
struct EmptyInit {
    EmptyInit() {}
};

extern "C" {
extern void MB_End(void);
extern u32 MB_GetSegmentLength(FSFile *file);
extern int MB_Init(void *work, const MBUserInfo *user, int ggid0, int ggid1, u16 tgid, int dma);
extern int MB_ReadSegment(FSFile *file, void *buf, u32 len);
extern int MB_RegisterFile(MBGameRegistry *game_reg, const void *buf);
extern int MB_SetParentCommParam(int a, int b, int c);
extern int MB_StartParent(int param0);
extern void OS_GetMacAddress(void *p);
extern void OS_GetOwnerInfo(void *dst);
extern int OS_GetTickLo(void);
extern void WBT_MpChildRecvHook(int data, int length);
extern void WBT_MpParentRecvHook(int data, int length, int aid);

extern void WaitForVBlank(void);
extern void ReadTouchPanel(TPData *out);
extern WMErrCode WMi_SetMPParentFlag(WMCallbackFunc callback, u32 param);

extern const char gWbtBlockUserData[32] = {0};
u8 gLinkPresentPlayerCount = 1;
u8 gLinkNeedsBuffers __attribute__((aligned(4))) = 1;
int gChannelMeasureState = 3;

char sForceWakeupCardMessage[72] =
    "WFSi_ForceWakeupCard() called! (unknown bug has been force-recovered)\x0a";
char sWfsRomArchiveName[] = "rom";
u8 gLinkInitialized;
u8 gChannelMeasureCandidateCount;
u8 gProfileExchangeCountdown;
u8 gLinkResyncCountdown;
u8 gOwnerLanguage;
u8 gLinkMode;
u8 gLinkPostedPlayerCount;
unsigned char gChannelMeasureDone;
u8 gLinkLocalPlayerId;
unsigned short gLinkBufferMode;
s16 gChannelMeasureOutcome;
u16 gLinkStatusFlags;
u16 gParentTgid;
unsigned short gWirelessAid;
unsigned short gLinkChannel;
unsigned short gWirelessEntryOpen;
u16 gLinkHandshakePassed;
unsigned short gChannelMeasureBestRatio;
int gWfsStat;
void *gMbWorkBuffer;
s32 gDownloadPlayStopRequest;

WMParentParam *gWirelessParentParam;

void *gLinkUnusedBuffer;
void *gWmSystemBuffer;
s32 gDownloadPlayParentStep;
WMBssDesc *gParentBssDesc;
unsigned int gMpSendBufferSize;
int gWirelessTargetMode;
void *gMpSendBuffer;
unsigned int gMpRecvBufferSize;
void *gMpRecvBuffer;
s32 gDownloadPlayUnusedStep;
int gDownloadPlayWaitReleased;
WMDataSharingInfo *gDataSharingInfo;
s32 gDownloadPlayAllBootable;
void *gMbSegmentBuffer;
WMDataSet *gDataSharingSet;
int gWfsInitialized;
int gWfsUnusedFlag;
int gWfsWakeupCardCounter;
ChannelMeasureCallback gChannelMeasureCallback;
int gWirelessStatus;
int gPrevLinkMode;
u8 gDownloadPlayChildAccepted[4];
extern u8 gDownloadPlayChildAcceptedFromAid1[];
u16 gPlayerMacAddresses[4][3];
u16 gDownloadPlayMacAddresses[4][3];
extern u16 gDownloadPlayMacAddressesFromAid1[][3];
u16 gChannelMeasureCandidates[0xe];
MBGameRegistry gLinkGameRegistry;

u8 gLinkSendPacket[0x20] __attribute__((aligned(32)));

WMParentParam gLinkParentParamTemplate;

MBUserInfo gPlayerProfiles[4];
MBUserInfo gDownloadPlayProfiles[4];
PlayerInputRecord gLocalInputRecord;
PlayerInputRecord gPlayerInputRecords[4];
char gWfsTaskBlock[0x498];

extern OSThread gWfsTaskThread;

WMStatus gWmStatus __attribute__((aligned(32)));
WFSWork gWfsWork __attribute__((aligned(32)));
extern char gWfsWorkContext[];
extern char gWfsRecvMsgArgs[];
extern u8 gWfsRecvMsgPacketLows[];
extern u8 gWfsRecvMsgTailBytes[];

int Wireless_Reset(void);
int Link_PollHandshake(void);
void Link_ClearHandshakeLatch(void);
int Link_IsLoadSignalRaised(void);
void Link_RaiseLoadRequest(void);
void Link_Step(void);
void Link_StepLocal(void);
void Link_StepDownloadPlayParent(void);
void Link_OnChannelMeasured(ChannelMeasureReply *reply);
void Link_OnParentStateChanged(u16 aid, u32 status, void *arg);
void Link_StepWireless(void);
void *Link_AllocateOrFree(void *arg, unsigned int size, void *ptr);
void Link_OnWfsStateChanged(int state);
void ChannelMeasure_Report(int x);
void ChannelMeasure_SetState(int v);
void ChannelMeasure_EndWm(void);
void ChannelMeasure_Finish(short v);
int ChannelMeasure_MeasureNext(u16 channel);
void ChannelMeasure_Begin(void);
void ChannelMeasure_WmCallback(void *arg);
int Wireless_StartDataSharing(void);
int Wireless_StartMP(void);
int Wireless_StartConnect(void);
int Wireless_StartParent(void);
int Wireless_SetParentParameter(void);
int Wireless_SetIndicationCallback(void);
int Wireless_PowerOff(void);
int Wireless_PowerOn(void);
int Wireless_Disable(void);
int Wireless_Enable(void);
int Wireless_SetEntry(void);
void Wireless_OnStartMP(void *arg);
void Wireless_OnStartConnect(void *arg);
void Wireless_OnStartParent(void *arg);
void Wireless_OnSetParentParameter(void *arg);
void Wireless_OnReset(void *arg);
void Wireless_OnIndication(void *arg);
void Wireless_OnPowerOff(void *arg);
void Wireless_OnPowerOn(void *arg);
void Wireless_OnDisable(void *arg);
void Wireless_OnEnable(void *arg);
void Wireless_OnSetEntry(void *arg);
void Wireless_ReloadParentParam(void);
void *Wireless_GetSharedData(unsigned short aid);
int Wireless_StepDataSharing(unsigned char *sendData, unsigned short *out);
int Wireless_GetAid(void);
int Wireless_GetStatus(void);
void Wireless_Shutdown(void);
void Wireless_StartAsChild(void);
void Wireless_StartAsParent(void);
void Link_AllocateBuffers(unsigned short arg);
void WFS_EnableSync(u32 val);
int WFS_GetCurrentBitmap(void);
int WFS_GetStatus(void);
void WFS_End(void);
void WFS_Start(void);
void WFSi_OnChildSystemCallback(void *arg);
void WFSi_ReallocBitmap(WFSChildContext *child, int n);
void WFSi_OnParentSystemCallback(void *arg);
void WFSi_ForceWakeupCard(void);
void WFSi_PortCallback(void *arg);
void WFSi_OnSetMPDataDone(void *arg);
void WFSi_SetMPData(void);
void WFSi_ReadRequest(FSFile *file);
void WFSi_FromBusyToFree(WFSParentContext *area, WFSiFileList *node);
void WFSi_FromAliveToBusy(WFSParentContext *area, WFSiFileList *node);
void WFSi_FromBusyToAlive(WFSParentContext *area, WFSiFileList *node);
WFSiFileList *WFSi_FromFreeToBusy(WFSParentContext *area);
void WFSi_MoveList(WFSiFileList **from, WFSiFileList **to, WFSiFileList *node);
WFSiFileList *WFSi_FindAliveForID(WFSParentContext *area, int blockId);
WFSiFileList *WFSi_FindBusy(WFSParentContext *area, int offset, int size);
WFSiFileList *WFSi_FindAlive(WFSParentContext *area, int offset, int size);
void WFSi_SendOpenAck(char *r7, WFSiFileList *node, int);
void WFSi_SendAck(void);
void WFSi_OnSendMessageDone(void *arg);
void WFSi_EndTaskThread(void);
void WFSi_CreateTaskThread(void);
void WFSi_TaskThread(void);
void WFSi_NotifyBusy(void);
int WFSi_ReplaceRomArchive(int *r6);
void WFSi_LoadTables(void);
int WFSi_RomArchiveProc(FSFile *self, int sel);
int WFSi_WriteRomCallback(FSArchive *p_arc, const void *src, u32 pos, u32 size);
int WFSi_ReadRomCallback(FSArchive *p_arc, void *dst, u32 pos, u32 size);
int MacAddress_IsZero(unsigned short *o);
int MacAddress_Equals(unsigned short *a, unsigned short *b);
void WaitForVBlank_Veneer(void);
u64 Tick_GetMicroseconds(void);
u64 Tick_GetMilliseconds(void);
void OS_InitTick_Veneer(void);

void WFS_Init(int isParent, int port, void (*stateCallback)(int),
                   void *(*allocFunc)(void *arg, unsigned int size, void *ptr), void *allocArg);

void OS_InitTick_Veneer(void) {
    OS_InitTick();
}

u64 Tick_GetMilliseconds(void) {
    return OS_GetTick() * TICK_PRESCALER / (HW_SYSTEM_CLOCK / MILLIS_PER_SECOND);
}

u64 Tick_GetMicroseconds(void) {
    return OS_GetTick() * (TICK_PRESCALER * MILLIS_PER_SECOND) / (HW_SYSTEM_CLOCK / MILLIS_PER_SECOND);
}

void WaitForVBlank_Veneer(void) {
    WaitForVBlank();
}

int MacAddress_Equals(unsigned short *a, unsigned short *b) {
    int i;
    for (i = 0; i < LINK_MAC_SIZE / 2; i++) {
        if (a[i] != b[i])
            return 0;
    }
    return 1;
}

int MacAddress_IsZero(unsigned short *o) {
    int i;
    for (i = 0; i < LINK_MAC_SIZE / 2; i++) {
        if (o[i] != 0)
            return 0;
    }
    return 1;
}

int WFSi_ReadRomCallback(FSArchive *p_arc, void *dst, u32 pos, u32 size) {
    MI_CpuCopy8((const void *)pos, dst, size);
    return 0;
}

int WFSi_WriteRomCallback(FSArchive *p_arc, const void *src, u32 pos, u32 size) {
    return 1;
}

int WFSi_RomArchiveProc(FSFile *self, int sel) {
    switch (sel) {
    case 0:
        if (gWfsWork.state != WFS_STATE_READY)
            return FS_RESULT_ERROR;
        if (self->arg.readfile.len == 0)
            return 0;
        WFSi_ReadRequest(self);
        return FS_RESULT_PROC_ASYNC;
    case 1:
        return FS_RESULT_UNSUPPORTED;
    default:
        return FS_RESULT_PROC_UNKNOWN;
    }
}

void WFSi_LoadTables(void) {
    int sizes[WFS_NUM_ROM_REGIONS];
    const CARDRomRegion *ptrs[WFS_NUM_ROM_REGIONS];
    FSFile file;
    u32 sl;
    void *fp;
    int i;

    ptrs[0] = CARD_GetRomRegionFAT();
    ptrs[1] = CARD_GetRomRegionFNT();
    ptrs[2] = CARD_GetRomRegionOVT(MI_PROCESSOR_ARM9);
    ptrs[3] = CARD_GetRomRegionOVT(MI_PROCESSOR_ARM7);

    sl = 0;
    sl += sizeof(u32);
    i = 0;
    do {
        sizes[i] = (ptrs[i]->length + WFS_ROM_ALIGN_MASK) & ~WFS_ROM_ALIGN_MASK;
        sl += sizes[i] + sizeof(u32);
        i++;
    } while (i < WFS_NUM_ROM_REGIONS);

    fp = WFSi_Alloc(sl);

    if (gWfsWork.is_parent != 0) {
        FSArchive *sb;
        char *buf;
        int roundedSize;
        int j;

        sb = FS_FindArchive(sWfsRomArchiveName, WFS_ROM_ARCHIVE_NAME_LEN);
        buf = (char *)&((WFSTableBlock *)fp)->fat;
        FS_InitFile(&file);
        j = 0;

        do {
            const CARDRomRegion *p = ptrs[j];
            int origSize = p->length;
            int data0;
            int end;

            roundedSize = sizes[j];
            *(int *)buf = origSize;
            buf += sizeof(int);
            data0 = p->offset;
            end = roundedSize + data0;
            FS_OpenFileDirect(&file, sb, data0, end, -1);
            FS_ReadFile(&file, buf, roundedSize);
            FS_CloseFile(&file);
            buf += roundedSize;
            j++;
        } while (j < WFS_NUM_ROM_REGIONS);

        {
            Entry *entries = (Entry *)((WFSTableBlock *)fp)->fat.data;
            int count = ptrs[0]->length >> 3;
            u32 max = sl;
            int k;
            k = 0;
            if (count > 0) {
                do {
                    u32 diff = (u32)entries[k].end - (u32)entries[k].start;
                    if (max < diff)
                        max = diff;
                    k++;
                } while (k < count);
            }
            *(int *)fp = max;
        }

        DC_FlushRange(fp, sl);
        DC_WaitWriteBufferEmpty();
    }

    gWfsWork.table = fp;
    gWfsWork.table_size = sl;
}

int WFSi_ReplaceRomArchive(int *r6) {
    int r5;
    FSArchive *h;
    int r3;
    struct Pair arr[WFS_NUM_ROM_REGIONS];

    h = FS_FindArchive(sWfsRomArchiveName, WFS_ROM_ARCHIVE_NAME_LEN);
    FS_UnloadArchive(h);
    FS_SetArchiveProc(h, &WFSi_RomArchiveProc, -1);
    r5 = *r6;
    r6++;
    for (r3 = 0; r3 < WFS_NUM_ROM_REGIONS; r3++) {
        arr[r3].f0 = r6 + 1;
        arr[r3].f4 = *r6;
        r6 = (int *)((char *)arr[r3].f0 + ((arr[r3].f4 + WFS_ROM_ALIGN_MASK) & ~WFS_ROM_ALIGN_MASK));
    }
    FS_LoadArchive(h, 0, (u32)arr[0].f0, arr[0].f4, (u32)arr[1].f0, arr[1].f4,
                   &WFSi_ReadRomCallback, &WFSi_WriteRomCallback);
    FS_AttachOverlayTable(MI_PROCESSOR_ARM9, arr[2].f0, arr[2].f4);
    FS_AttachOverlayTable(MI_PROCESSOR_ARM7, arr[3].f0, arr[3].f4);
    return r5;
}

void WFSi_NotifyBusy(void) {
    OS_WakeupThreadDirect(&gWfsTaskThread);
}

void WFSi_TaskThread(void) {
    int i;
    WFSiFileList *node;
    FSArchive *arc = FS_FindArchive(sWfsRomArchiveName, WFS_ROM_ARCHIVE_NAME_LEN);
    WFSWork *work = &gWfsWork;
    char *base = gWfsWorkContext;

    while (1) {
        OSIntrMode irq = OS_DisableInterrupts();
        WFSParentContext *area = (WFSParentContext *)base;
        node = area->busy_list;
        while (node == 0) {
            if (work->state == 0) {
                OS_RestoreInterrupts(irq);
                return;
            }
            OS_SleepThread(0);
            node = area->busy_list;
        }
        OS_RestoreInterrupts(irq);

        if (node->stat == 1) {
            FS_OpenFileDirect(&node->file, arc, node->rom_src, node->rom_src + node->rom_len,
                              node->own_id);
            i = 0;
            {
                int val = 0;
                char *ptr = (char *)node->cache;
                for (; i < WFS_NUM_CACHE_PAGES; i++) {
                    node->page[i] = val;
                    FS_ReadFile(&node->file, ptr, WFS_PAGE_SIZE);
                    val += WFS_PAGE_SIZE;
                    ptr += WFS_PAGE_SIZE;
                }
            }
            node->ack_seq = 0;
            node->last_page = WFS_NUM_CACHE_PAGES - 1;
            node->busy_page = WFS_NUM_CACHE_PAGES;
            irq = OS_DisableInterrupts();
            WFSi_SendOpenAck(base, node, 1);
            OS_RestoreInterrupts(irq);
        } else {
            FS_CloseFile(&node->file);
            irq = OS_DisableInterrupts();
            WFSi_FromBusyToFree(area, node);
            OS_RestoreInterrupts(irq);
        }
    }
}

void WFSi_CreateTaskThread(void) {
    WFSiTask *blk = (WFSiTask *)gWfsTaskBlock;
    blk->threadQueue = 0;
    OS_CreateThread(&blk->thread, (void (*)(void *))WFSi_TaskThread, blk,
                    blk->stack + sizeof(blk->stack), sizeof(blk->stack), WFS_TASK_THREAD_PRIORITY);
    OS_WakeupThreadDirect(&blk->thread);
}

void WFSi_EndTaskThread(void) {
    WFSiTask *blk = (WFSiTask *)gWfsTaskBlock;
    if (OS_IsThreadTerminated(&blk->thread))
        return;
    do {
        OS_WakeupThreadDirect(&blk->thread);
        OS_JoinThread(&blk->thread);
    } while (!OS_IsThreadTerminated(&blk->thread));
}

void WFSi_OnSendMessageDone(void *arg) {
    WFSWork *g = &gWfsWork;
    if (g->state == 0)
        return;
    if (g->is_parent == 0)
        return;
    {
        WFSParentContext *s = &g->context.parent;
        s->msg_busy = 0;
        WFSi_SendAck();
    }
}

void WFSi_SendAck(void) {
    WFSParentContext *area = &FILE_SHARE_WORK->context.parent;
    WFSiMessage resizeMsg;
    WFSiMessage replyMsg;

    if (gWfsWork.is_parent == 0) {
        return;
    }
    if (area->msg_busy != 0) {
        return;
    }

    area->ack_bitmap &= area->all_bitmap;
    area->sync_bitmap &= area->all_bitmap;
    area->busy_bitmap &= area->all_bitmap;
    area->deny_bitmap &= area->all_bitmap;

    if (area->is_changing != 0 && area->busy_count == 0) {
        int newSize = area->new_packet_size;
        int childSize = gWfsWork.child_packet_size;
        int children;

        area->is_changing = 0;
        gWfsWork.parent_packet_size = newSize;
        WBT_SetPacketSize(newSize, childSize);

        children = area->deny_bitmap;
        if (children == 0) {
            return;
        }
        resizeMsg.type = 1;
        resizeMsg.flag = 0;
        resizeMsg.arg = 0;
        resizeMsg.pck_h = (u8)(gWfsWork.parent_packet_size >> 8);
        resizeMsg.pck_l = (u8)gWfsWork.parent_packet_size;
        WBT_PutUserData(children, &resizeMsg, WBT_SIZE_USER_DATA, WFSi_OnSendMessageDone);
        area->msg_busy = 1;
        area->deny_bitmap = 0;
    } else {
        int mask;
        WFSiMessage *first;
        int grouped;
        int i;
        int group;
        int bit;
        WFSiMessage *msg;
        u8 kind;
        int packetSize;
        int fileId;

        mask = area->ack_bitmap;
        if (mask == 0) {
            return;
        }
        group = area->sync_bitmap;
        first = 0;
        grouped = (group != 0 && group == (group & mask));
        if (grouped) {
            mask = group;
        } else {
            mask &= ~group;
        }

        msg = (WFSiMessage *)area->recv_msg;
        i = 0;
        for (;;) {
            bit = 1 << i;
            if (bit > mask) {
                break;
            }
            if (bit & mask) {
                if (first == 0) {
                    first = msg;
                } else if (first->type != msg->type || first->arg != msg->arg) {
                    mask &= ~bit;
                }
            }
            msg++;
            i++;
        }

        if (grouped && mask != group) {
            area->sync_bitmap = 0;
        }
        if (first == 0) {
            return;
        }

        switch (first->type) {
        case 0:
            first->type = 1;
            break;
        case WFS_MSG_RELEASE_REQUEST:
            first->type = WFS_MSG_RELEASE_REPLY;
            area->busy_bitmap &= ~mask;
            break;
        }

        kind = first->type;
        fileId = first->arg;
        packetSize = gWfsWork.parent_packet_size;
        replyMsg.type = kind;
        replyMsg.flag = 1;
        replyMsg.arg = fileId;
        replyMsg.pck_h = (u8)(packetSize >> 8);
        replyMsg.pck_l = (u8)packetSize;
        WBT_PutUserData(mask, &replyMsg, WBT_SIZE_USER_DATA, WFSi_OnSendMessageDone);
        area->msg_busy = 1;
        area->ack_bitmap &= ~mask;
    }
}

void WFSi_SendOpenAck(char *r7, WFSiFileList *node, int) {
    OSIntrMode saved = OS_DisableInterrupts();
    int mask;

    if (gWfsWork.state != 0) {
        int bit;
        int *q = &((WFSParentContext *)r7)->ack_bitmap;
        mask = node->req_bitmap;
        node->req_bitmap = 0;
        *q |= mask;
        if (node->ref <= 0) {
            unsigned int diff = FS_GetLength(&node->file);
            int fileId = node->own_id;
            WBT_RegisterBlock(&node->info, fileId, gWbtBlockUserData,
                              (diff <= WFS_PAGE_SIZE) ? node->cache[0] : 0, diff, 0);
            WFSi_FromBusyToAlive((WFSParentContext *)r7, node);
        }
        for (bit = 0;; bit++) {
            if ((1 << bit) > mask) {
                break;
            }
            if ((1 << bit) & mask) {
                node->ref++;
                ((WFSiMessage *)r7)->arg = node->own_id;
            }
            r7 += sizeof(WFSiMessage);
        }
    }
    OS_RestoreInterrupts(saved);
}

WFSiFileList *WFSi_FindAlive(WFSParentContext *area, int offset, int size) {
    WFSiFileList *node = area->alive_list;
    if (node == 0)
        return node;
    do {
        if (node->stat == WFS_NODE_READY && offset == node->file.prop.file.top &&
            size == FS_GetLength(&node->file))
            return node;
        node = node->next;
    } while (node != 0);
    return node;
}

WFSiFileList *WFSi_FindBusy(WFSParentContext *area, int offset, int size) {
    WFSiFileList *node;
    node = area->busy_list;
    while (node != 0) {
        if (node->stat == 1 && node->rom_src == offset && node->rom_len == size) {
            break;
        }
        node = node->next;
    }
    if (node == 0) {
        node = WFSi_FromFreeToBusy(area);
        node->ref = 0;
        node->rom_src = offset;
        node->rom_len = size;
        WFSi_NotifyBusy();
    }
    return node;
}

WFSiFileList *WFSi_FindAliveForID(WFSParentContext *area, int blockId) {
    WFSiFileList *node = area->alive_list;
    if (node == 0)
        return node;
    do {
        if (node->stat == WFS_NODE_READY && node->info.data_info.id == blockId)
            return node;
        node = node->next;
    } while (node != 0);
    return node;
}

void WFSi_MoveList(WFSiFileList **from, WFSiFileList **to, WFSiFileList *node) {
    OSIntrMode saved = OS_DisableInterrupts();
    WFSiFileList *cur = *from;
    if (cur == node) {
        *from = node->next;
        node->next = *to;
        *to = node;
    } else {
        while (cur != 0) {
            if (cur->next != node)
                break;
            cur->next = node->next;
            node->next = *to;
            *to = node;
            break;
        }
    }
    OS_RestoreInterrupts(saved);
}

WFSiFileList *WFSi_FromFreeToBusy(WFSParentContext *area) {
    WFSiFileList *node;
    node = area->free_list;
    WFSi_MoveList(&area->free_list, &area->busy_list, node);
    node->stat = 1;
    area->busy_count += 1;
    return node;
}

void WFSi_FromBusyToAlive(WFSParentContext *area, WFSiFileList *node) {
    WFSi_MoveList(&area->busy_list, &area->alive_list, node);
    node->stat = WFS_NODE_READY;
}

void WFSi_FromAliveToBusy(WFSParentContext *area, WFSiFileList *node) {
    WFSi_MoveList(&area->alive_list, &area->busy_list, node);
    node->stat = WFS_NODE_RELEASING;
}

void WFSi_FromBusyToFree(WFSParentContext *area, WFSiFileList *node) {
    WFSi_MoveList(&area->busy_list, &area->free_list, node);
    node->stat = 0;
    area->busy_count -= 1;
}

void WFSi_ReadRequest(FSFile *file) {
    OpenRequest m;
    int packetSize;
    int len;
    int pos;
    WFSi_ReallocBitmap(&gWfsWork.context.child, file->arg.readfile.len);
    gWfsWork.target_file = file;
    len = file->arg.readfile.len;
    pos = file->prop.file.pos;
    m.kind = 0;
    m.length = len;
    packetSize = gWfsWork.parent_packet_size;
    m.offset = pos;
    m.packetSizeHigh = (packetSize >> 8) & 0xff;
    m.packetSizeLow = (u8)packetSize;
    WBT_PutUserData(1, &m, WBT_SIZE_USER_DATA, WFSi_OnSendMessageDone);
}

void WFSi_SetMPData(void) {
    WFSWork *work = &gWfsWork;
    int f0 = work->is_parent;
    u16 a;
    u16 r;
    if (f0 != 0)
        a = (u16)work->parent_packet_size;
    else
        a = (u16)work->child_packet_size;
    if (work->send_idle == 0)
        return;
    {
        unsigned char *sub = work->send_buf;
        if (f0 != 0)
            r = WBT_MpParentSendHook(sub, a);
        else
            r = WBT_MpChildSendHook(sub, a);
        work->is_running = WM_SetMPDataToPort(WFSi_OnSetMPDataDone, (u16 *)sub, r, WFS_SEND_ALL_AIDS,
                                              work->port, WM_PRIORITY_LOW) == WM_ERRCODE_OPERATING;
    }
    work->send_idle = gWfsWork.is_running == 0;
}

void WFSi_OnSetMPDataDone(void *arg) {
    WFSWork *g = &gWfsWork;
    if (g->state == 0)
        return;
    g->send_idle = 1;
    WFSi_SendAck();
    WFSi_SetMPData();
}

void WFSi_PortCallback(void *arg) {
    WMPortRecvCallback *cb = (WMPortRecvCallback *)arg;
    WFSWork *g = FILE_SHARE_WORK;
    WFSParentContext *base = &g->context.parent;

    if (g->state == 0)
        return;

    switch (cb->state) {
    case WM_STATECODE_CONNECTED:
        if (g->is_parent == 0)
            return;
        if (g->is_running != 0)
            return;
        WFSi_SetMPData();
        return;
    case WM_STATECODE_DISCONNECTED:
        if (g->is_parent == 0)
            return;
        base->all_bitmap &= ~(1 << cb->aid);
        return;
    case WM_STATECODE_PORT_RECV: {
        s32 data = (s32)cb->data;
        u32 length = cb->length;
        if (g->is_parent != 0) {
            u32 aid = cb->aid;
            base->all_bitmap |= (1 << aid);
            WBT_MpParentRecvHook(data, length, aid);
        } else {
            WBT_MpChildRecvHook(data, length);
        }
        return;
    }
    }
}

void WFSi_ForceWakeupCard(void) {
    OSIntrMode state;
    u32 ie;
    u32 iflags;

    state = OS_DisableInterrupts();
    ie = REG_IE;
    iflags = REG_IF;

    if ((iflags & OS_IE_CARD_DATA) && !(ie & OS_IE_CARD_DATA)) {
        OS_EnableIrqMask(OS_IE_CARD_DATA);
        OS_PutString(sForceWakeupCardMessage);
        gWfsStat = 0x80000000;
    }

    OS_RestoreInterrupts(state);
}

void WFSi_OnParentSystemCallback(void *arg) {
    int sb;
    int type;
    u32 r6;
    WFSiFileList *p;
    WBTPrepareSendDataCallback *n;
    WBTCommand *cmd = (WBTCommand *)arg;

    sb = WBT_AidbitmapToAid(cmd->peer_bmp);
    if (cmd->command != WBT_CMD_SYSTEM_CALLBACK)
        return;

    type = cmd->event;

    switch (type) {
    case WBT_CMD_REQ_SYNC:
        break;

    case WBT_CMD_REQ_GET_BLOCK_DONE:
        break;

    case WBT_CMD_REQ_USER_DATA: {
        r6 = sb * sizeof(WFSiMessage);
        RawMsg *m = (RawMsg *)cmd->u.user_data.data;
        char *base = gWfsWorkContext;
        WFSParentContext *area = (WFSParentContext *)base;
        int kind;

        *(int *)(base + r6) = *(int *)m;
        *(int *)(gWfsRecvMsgArgs + r6) = m->w1;
        gWfsRecvMsgPacketLows[r6] = m->b8;
        {
            u8 *b9b = gWfsRecvMsgTailBytes;
            u8 *d9 = b9b + r6;
            u8 b9v = m->b9;
            u8 bav = m->ba;
            b9b = b9b ? b9b : b9b;
            b9b[r6] = b9v;
            d9[1] = bav;
            d9[2] = m->bb;
        }

        kind = m->f0;

        switch (kind) {
        case 0: {
            u32 nib1 = m->f8;
            u32 unk18v = m->w1;
            int val = (m->f4 << 8) | m->b8;

            if (area->is_changing != 0 || val != gWfsWork.parent_packet_size) {
                area->is_changing = 1;
                area->deny_bitmap |= (1 << sb);
                area->busy_bitmap |= (1 << sb);
            } else {
                WFSiFileList *p = WFSi_FindAlive(area, unk18v, nib1);

                if (p != 0) {
                    area->ack_bitmap |= (1 << sb);
                    *(int *)(base + r6 + 4) = p->own_id;
                    p->ref += 1;
                } else {
                    WFSiFileList *q = WFSi_FindBusy(area, unk18v, nib1);
                    q->req_bitmap |= (1 << sb);
                }

                area->busy_bitmap |= (1 << sb);
            }
            break;
        }
        case WFS_MSG_RELEASE_REQUEST: {
            OSIntrMode saved = OS_DisableInterrupts();
            WFSiFileList *p;

            area->ack_bitmap |= (1 << sb);
            p = WFSi_FindAliveForID((WFSParentContext *)base, m->w1);

            if (p != 0) {
                p->ref -= 1;
                if (p->ref <= 0) {
                    p->req_bitmap = 0;
                    WBT_UnregisterBlock(m->w1);
                    WFSi_FromAliveToBusy((WFSParentContext *)base, p);
                    WFSi_NotifyBusy();
                }
            }

            OS_RestoreInterrupts(saved);
            break;
        }
        }

        break;
    }

    case WBT_CMD_PREPARE_SEND_DATA: {
        char *base = gWfsWorkContext;
        int key;

        n = &cmd->u.prepare_send_data;
        key = n->block_id;
        int shortVal, p94, unk18v;
        int i;

        gWfsWakeupCardCounter += 1;
        if (gWfsWakeupCardCounter >= WFS_WAKEUP_CARD_FRAMES) {
            WFSi_ForceWakeupCard();
            gWfsWakeupCardCounter = 0;
        }

        n->data_ptr = 0;
        p = WFSi_FindAliveForID((WFSParentContext *)base, key);
        if (p == 0)
            break;

        shortVal = n->own_packet_size;
        p94 = p->ack_seq;
        unk18v = n->block_seq_no;

        if (p->busy_page != WFS_NUM_CACHE_PAGES) {
            if (!FS_IsBusy(&p->file))
                p->busy_page = WFS_NUM_CACHE_PAGES;
        }

        {
            int prod = shortVal * p94;
            int cnt2;

            p->ack_seq = unk18v;
            cnt2 = p->busy_page;

            for (i = 0; i < WFS_NUM_CACHE_PAGES; i++) {
                if (i != cnt2) {
                    int rem = prod - p->page[i];
                    if (rem >= 0 && rem + shortVal <= WFS_PAGE_SIZE) {
                        n->block_seq_no = p94;
                        n->data_ptr = p->cache[i] + rem;
                        gWfsWakeupCardCounter = 0;
                        break;
                    }
                }
            }
        }

        if (p->busy_page != WFS_NUM_CACHE_PAGES)
            break;

        {
            int j;
            int prod2 = shortVal * unk18v;

            for (j = 0; j < WFS_NUM_CACHE_PAGES; j++) {
                int rem = prod2 - p->page[j];

                if (rem >= 0 && rem + shortVal <= WFS_PAGE_SIZE)
                    break;
            }

            if (j < WFS_NUM_CACHE_PAGES)
                break;

            {
                int nxt = p->last_page;
                int masked;

                do {
                    nxt++;
                    if (nxt >= WFS_NUM_CACHE_PAGES)
                        nxt = 0;
                } while (nxt == i);

                p->last_page = nxt;
                p->busy_page = nxt;
                masked = prod2 & -WFS_PAGE_ALIGN;
                p->page[nxt] = masked;
                FS_SeekFile(&p->file, masked, FS_SEEK_SET);
                FS_ReadFileAsync(&p->file, p->cache[nxt], WFS_PAGE_SIZE);
            }
        }

        break;
    }
    }
}

void WFSi_ReallocBitmap(WFSChildContext *child, int n) {
    void *work;
    unsigned int size;
    if (n < 0) {
        n = child->max_file_size;
        child->max_file_size = 0;
    }
    if ((unsigned int)child->max_file_size >= (unsigned int)n)
        return;
    child->max_file_size = n;
    WFSi_Free(child->recv_pkt_bmp_buf);
    {
        u32 payload = gWfsWork.parent_packet_size - 0xe;
        size = (child->max_file_size + payload - 1) / payload;
    }
    size = ((size + 0x1f) >> 2) << 4;
    work = WFSi_Alloc(size);
    child->recv_pkt_bmp_buf = work;
    child->recv_buf_packet_bmp_table[0] = child->recv_pkt_bmp_buf;
}

void WFSi_OnChildSystemCallback(void *arg) {
    WBTCommand *cmd = (WBTCommand *)arg;
    int aid = WBT_AidbitmapToAid(cmd->peer_bmp);
    WFSChildContext *child = &gWfsWork.context.child;
    switch (cmd->command) {
    case WBT_CMD_REQ_SYNC:
        if (cmd->target_bmp != 0) {
            return;
        }
        gWfsWork.parent_packet_size = cmd->u.sync.peer_packet_size + WFS_PACKET_OVERHEAD;
        gWfsWork.child_packet_size = cmd->u.sync.my_packet_size + WFS_PACKET_OVERHEAD;
        if (gWfsWork.state != WFS_STATE_READY) {
            WBT_GetBlockInfo(1, 0, child->block_info_table, WFSi_OnChildSystemCallback);
            return;
        }
        if (gWfsWork.target_file != 0) {
            WFSi_ReadRequest(gWfsWork.target_file);
        }
        return;

    case WBT_CMD_REQ_GET_BLOCKINFO:
        child->recv_buf_table[aid] = gWfsWork.table;
        WBT_GetBlock(1, WFS_TABLE_BLOCK_ID, child->recv_buf_table, gWfsWork.table_size,
                     child->recv_buf_packet_bmp_table, WFSi_OnChildSystemCallback);
        return;

    case WBT_CMD_REQ_GET_BLOCK:
        if (cmd->target_bmp != 0) {
            return;
        }
        if (gWfsWork.state != WFS_STATE_READY) {
            DC_FlushRange(gWfsWork.table, gWfsWork.table_size);
            WFSi_ReplaceRomArchive((int *)gWfsWork.table);
            gWfsWork.state = WFS_STATE_READY;
            if (gWfsWork.state_func != 0) {
                gWfsWork.state_func(0);
            }
            return;
        }
        {
            WFSiMessage msg;
            u32 region = child->block_id;
            int packetSize;
            msg.type = WFS_MSG_RELEASE_REQUEST;
            msg.flag = 1;
            packetSize = gWfsWork.parent_packet_size;
            msg.arg = region;
            msg.pck_h = (u8)(packetSize >> 8);
            msg.pck_l = (u8)packetSize;
            WBT_PutUserData(1, &msg, WBT_SIZE_USER_DATA, WFSi_OnSendMessageDone);
        }
        return;

    case WBT_CMD_SYSTEM_CALLBACK: {
        WFSiMessage *m;
        if (cmd->event != WBT_CMD_REQ_USER_DATA) {
            return;
        }
        m = (WFSiMessage *)cmd->u.user_data.data;
        switch (m->type) {
        case 1:
            if (m->flag == 0) {
                WBT_RequestSync(1, WFSi_OnChildSystemCallback);
                return;
            }
            child->block_id = m->arg;
            child->recv_buf_table[aid] = gWfsWork.target_file->arg.readfile.dst;
            WBT_GetBlock(1, child->block_id, child->recv_buf_table,
                         gWfsWork.target_file->arg.readfile.len,
                         child->recv_buf_packet_bmp_table, WFSi_OnChildSystemCallback);
            return;

        case WFS_MSG_RELEASE_REPLY: {
            FSFile *p = gWfsWork.target_file;
            FSArchive *arc = p->arc;
            gWfsWork.target_file = 0;
            p->prop.file.pos += p->arg.readfile.len;
            FS_NotifyArchiveAsyncEnd(arc, FS_RESULT_SUCCESS);
            return;
        }
        }

        return;
    }
    }
}

static inline void FlushFileShareArea(char *base, unsigned int size) {
    DC_FlushRange(base, size);
}

void WFS_Init(int isParent, int port, void (*stateCallback)(int),
                   void *(*allocFunc)(void *arg, unsigned int size, void *ptr), void *allocArg) {
    WFSWork *G = &gWfsWork;
    OSIntrMode state = OS_DisableInterrupts();
    if (gWfsInitialized != 0) {
        OS_RestoreInterrupts(state);
    } else {
        gWfsInitialized = 1;
        OS_RestoreInterrupts(state);

        G->is_parent = isParent;
        G->port = port;
        G->send_idle = 0;
        G->is_running = 0;
        G->state = 1;
        G->state_func = stateCallback;
        G->alloc_func = allocFunc;
        G->alloc_arg = allocArg;
        G->target_file = 0;
        G->table_size = 0;
        G->table = 0;
        G->parent_packet_size = 0;
        G->child_packet_size = WFS_PACKET_OVERHEAD;
        gWfsUnusedFlag = 0;
        if (WM_SetPortCallback((u16)port, WFSi_PortCallback, 0) != 0)
            OS_Terminate();
        FS_Init(FS_DMA_NOT_USE);

        if (G->is_parent != 0) {
            {
                char *base = (char *)&G->context;
                WFSiFileList *node;
                WFSiFileList *next;
                WFSiFileList *saved;
                char *zero;
                WFSiFileList *end;
                FlushFileShareArea(base, sizeof(WFSParentContext));
                DC_WaitWriteBufferEmpty();
                WFSParentContext *nodes = (WFSParentContext *)base;
                saved = nodes->list;
                zero = 0;
                node = saved;
                next = node + 1;
                end = ((int)next & 1) ? nodes->list + WFS_NUM_NODES : nodes->list + WFS_NUM_NODES;
                nodes->free_list = saved;
                if (next < end) {
                    do {
                        node->next = node + 1;
                        FS_InitFile(&node->file);
                        node->ref = (int)zero;
                        node->stat = (int)zero;
                        node->own_id = (((int)node + 0xcc00cc0) - (int)saved) / FILE_SHARE_NODE_SIZE;
                        node += 1;
                    } while (node + 1 < end);
                }
                node->next = 0;
                WFSParentContext *area = (WFSParentContext *)base;
                area->sync_bitmap = 0;
                area->ack_bitmap = 0;
                area->msg_busy = 0;
                area->alive_list = 0;
                area->busy_list = 0;
                G->parent_packet_size = WFS_PARENT_PACKET_SIZE;
                area->all_bitmap = 1;
                area->busy_bitmap = 0;
                area->is_changing = 0;
                area->deny_bitmap = 0;
                area->busy_count = 0;
                area->new_packet_size = G->parent_packet_size;
                FlushFileShareArea(base, sizeof(WFSParentContext));
                DC_WaitWriteBufferEmpty();
                WBT_InitParent(G->parent_packet_size, G->child_packet_size,
                               WFSi_OnParentSystemCallback);
                WFSi_LoadTables();
            }
            {
                WFSParentContext *area = &G->context.parent;
                WFSiFileList *nd;
                nd = area->free_list;
                area->free_list = nd->next;
                MI_CpuClear8(nd, FILE_SHARE_NODE_SIZE);

                WBT_RegisterBlock(&nd->info, WFS_TABLE_BLOCK_ID, gWbtBlockUserData, G->table,
                                  gWfsWork.table_size, 0);
                nd->next = area->alive_list;
                area->alive_list = nd;
                nd->ref = 1;
                WFSi_CreateTaskThread();
            }
        } else {
            char *base = (char *)&G->context;
            WFSChildContext *arr = (WFSChildContext *)base;
            int i;
            char *p;
            FlushFileShareArea(base, sizeof(WFSChildContext));
            DC_WaitWriteBufferEmpty();
            p = base + WFS_CHILD_BLOCK_INFO_OFFSET;
            for (i = 0; i < WFS_NUM_AIDS; i++) {
                arr->block_info_table[i] = p;
                arr->recv_buf_table[i] = 0;
                arr->recv_buf_packet_bmp_table[i] = 0;
                p += WFS_BLOCK_INFO_SIZE;
            }
            arr->recv_pkt_bmp_buf = 0;
            arr->block_id = 0;
            G->parent_packet_size = WFS_CHILD_INIT_PACKET_SIZE;
            arr->max_file_size = WFS_MAX_FILE_SIZE;
            WFSi_ReallocBitmap(arr, -1);
            G->parent_packet_size = 0;
            WFSi_LoadTables();
            WFSi_ReallocBitmap(arr, gWfsWork.table_size);
            FlushFileShareArea(base, sizeof(WFSChildContext));
            DC_WaitWriteBufferEmpty();
            WBT_InitChild(WFSi_OnChildSystemCallback);
        }
    }
    OS_RestoreInterrupts(state);
}

void WFS_Start(void) {
    int old;
    gWfsStat = 1;
    old = gWfsWork.is_parent;
    gWfsWork.send_idle = 1;
    if (old == 0) {
        WFSChildContext *child = &gWfsWork.context.child;
        WM_ReadStatus(&child->status);
        WBT_SetOwnAid(child->status.aid);
        WBT_RequestSync(1, WFSi_OnChildSystemCallback);
    } else {
        void (*fn)(int);
        gWfsWork.state = WFS_STATE_READY;
        fn = gWfsWork.state_func;
        if (fn != 0) {
            fn(0);
        }
    }
    WFSi_SetMPData();
}

void WFS_End(void) {
    WFSWork *work = &gWfsWork;
    OSIntrMode saved0 = OS_DisableInterrupts();

    if (gWfsInitialized != 0) {
        void *table = work->table;

        if (table != 0) {
            WFSi_Free(table);
            work->table = 0;
            work->table_size = 0;
        }

        work->state = 0;

        if (gWfsWork.is_parent == 0) {
            FSFile *p = work->target_file;
            WFSChildContext *child = &work->context.child;
            if (p != 0) {
                FSArchive *arc = p->arc;
                work->target_file = 0;
                FS_NotifyArchiveAsyncEnd(arc, FS_RESULT_ERROR);
            }
            WFSi_Free(child->recv_pkt_bmp_buf);
        } else {
            WFSi_EndTaskThread();
        }

        WBT_End();
        gWfsInitialized = 0;
    }

    OS_RestoreInterrupts(saved0);
}

int WFS_GetStatus(void) {
    return gWfsWork.state;
}

int WFS_GetCurrentBitmap(void) {
    return gWfsWork.context.parent.all_bitmap;
}

void WFS_EnableSync(u32 val) {
    OSIntrMode saved = OS_DisableInterrupts();
    gWfsWork.context.parent.sync_bitmap = val & ~1u;
    OS_RestoreInterrupts(saved);
}

void Link_AllocateBuffers(unsigned short arg) {
    gLinkBufferMode = arg;
    gWirelessStatus = WIRELESS_IDLE;
    gWirelessAid = 0;
    gWirelessEntryOpen = 1;
    gWmSystemBuffer = Memory::Allocate(LINK_WM_SYSTEM_BUF_SIZE, LINK_ALLOC_ALIGN);
    gWirelessParentParam = (WMParentParam *)Memory::Allocate(sizeof(WMParentParam), LINK_ALLOC_ALIGN);
    gLinkUnusedBuffer = Memory::Allocate(LINK_UNUSED_BUFFER_SIZE, LINK_ALLOC_ALIGN);
    gParentBssDesc = (WMBssDesc *)Memory::Allocate(sizeof(WMBssDesc), LINK_ALLOC_ALIGN);
    if (MB_IsMultiBootChild()) {
        MB_ReadMultiBootParentBssDesc(gParentBssDesc, LINK_MB_PARENT_MAX_SIZE, LINK_MB_CHILD_MAX_SIZE, 0, 1);
        gLinkChannel = gParentBssDesc->channel;
        ++gParentBssDesc->gameInfo.tgid;
    }
    gDataSharingInfo = (WMDataSharingInfo *)Memory::Allocate(sizeof(WMDataSharingInfo), LINK_ALLOC_ALIGN);
    gDataSharingSet = (WMDataSet *)Memory::Allocate(sizeof(WMDataSet), LINK_ALLOC_ALIGN);
    gMpSendBufferSize = LINK_MP_SEND_BUF_SIZE;
    gMpSendBuffer = Memory::Allocate(LINK_MP_SEND_BUF_SIZE, LINK_ALLOC_ALIGN);
    gMpRecvBufferSize = LINK_MP_RECV_BUF_SIZE;
    gMpRecvBuffer = Memory::Allocate(LINK_MP_RECV_BUF_SIZE, LINK_ALLOC_ALIGN);
    gLinkParentParamTemplate.channel = gLinkChannel;
    WM_Init(gWmSystemBuffer, 1);
}

void Wireless_StartAsParent(void) {
    switch (gWirelessStatus) {
    case WIRELESS_IDLE:
        gWirelessStatus = WIRELESS_STARTING;
        gWirelessTargetMode = WIRELESS_PARENT;
        Wireless_Enable();
        break;
    case WIRELESS_STARTING:
        gWirelessTargetMode = WIRELESS_PARENT;
        break;
    case WIRELESS_CHILD:
        gWirelessTargetMode = WIRELESS_PARENT;
        Wireless_Reset();
        break;
    case WIRELESS_ERROR:
    case WIRELESS_PARENT:
        break;
    }
}

void Wireless_StartAsChild(void) {
    switch (gWirelessStatus) {
    case WIRELESS_IDLE:
        gWirelessStatus = WIRELESS_STARTING;
        gWirelessTargetMode = WIRELESS_CHILD;
        Wireless_Enable();
        break;
    case WIRELESS_STARTING:
        gWirelessTargetMode = WIRELESS_CHILD;
        break;
    case WIRELESS_PARENT:
        gWirelessTargetMode = WIRELESS_CHILD;
        Wireless_Reset();
        break;
    case WIRELESS_ERROR:
    case WIRELESS_CHILD:
        break;
    }
}

void Wireless_Shutdown(void) {
    switch (gWirelessStatus) {
    case WIRELESS_IDLE:
        break;
    case WIRELESS_ERROR:
        break;
    case WIRELESS_STARTING:
        gWirelessTargetMode = WIRELESS_IDLE;
        break;
    case WIRELESS_PARENT:
    case WIRELESS_CHILD:
        gWirelessTargetMode = WIRELESS_IDLE;
        Wireless_Reset();
        break;
    }
}

int Wireless_GetStatus(void) {
    return gWirelessStatus;
}

int Wireless_GetAid(void) {
    return gWirelessAid;
}

int Wireless_StepDataSharing(unsigned char *sendData, unsigned short *out) {
    if (WM_StepDataSharing(gDataSharingInfo, sendData, gDataSharingSet) != WM_ERRCODE_SUCCESS)
        return 0;
    *out = gDataSharingSet->receivedBitmap;
    return 1;
}

void *Wireless_GetSharedData(unsigned short aid) {
    return WM_GetSharedDataAddress(gDataSharingInfo, gDataSharingSet, aid);
}

void Wireless_ReloadParentParam(void) {
    MI_CpuCopy32(&gLinkParentParamTemplate, gWirelessParentParam, sizeof(WMParentParam));
    gParentTgid = gParentTgid + 1;
    gWirelessParentParam->tgid = gParentTgid;
}

void Wireless_OnSetEntry(void *arg) {}

void Wireless_OnEnable(void *arg) {
    WMCallback *cb = (WMCallback *)arg;

    if (cb->errcode == WM_ERRCODE_SUCCESS) {
        switch (gWirelessTargetMode) {
        case WIRELESS_IDLE:
            Wireless_Disable();
            return;
        case WIRELESS_PARENT:
        case WIRELESS_CHILD:
            Wireless_PowerOn();
            return;
        }
        return;
    }
    gWirelessStatus = WIRELESS_ERROR;
}

void Wireless_OnDisable(void *arg) {
    WMCallback *cb = (WMCallback *)arg;

    if (cb->errcode == WM_ERRCODE_SUCCESS) {
        switch (gWirelessTargetMode) {
        case WIRELESS_IDLE:
            gWirelessStatus = WIRELESS_IDLE;
            break;
        case WIRELESS_PARENT:
            gWirelessStatus = WIRELESS_IDLE;
            Wireless_StartAsParent();
            break;
        case WIRELESS_CHILD:
            gWirelessStatus = WIRELESS_IDLE;
            Wireless_StartAsChild();
            break;
        }
    } else {
        gWirelessStatus = WIRELESS_ERROR;
    }
}

void Wireless_OnPowerOn(void *arg) {
    WMCallback *cb = (WMCallback *)arg;

    if (cb->errcode == WM_ERRCODE_SUCCESS) {
        switch (gWirelessTargetMode) {
        case WIRELESS_IDLE:
            Wireless_PowerOff();
            return;
        case WIRELESS_PARENT:
            if (Wireless_SetIndicationCallback() == 0)
                return;
            Wireless_ReloadParentParam();
            if (Wireless_SetParentParameter() != 0)
                return;
            gWirelessTargetMode = WIRELESS_IDLE;
            Wireless_Reset();
            return;
        case WIRELESS_CHILD:
            if (Wireless_SetIndicationCallback() != 1)
                return;
            if (Wireless_StartConnect() != 0)
                return;
            gWirelessTargetMode = WIRELESS_IDLE;
            Wireless_Reset();
            return;
        }
    } else {
        gWirelessStatus = WIRELESS_ERROR;
    }
}

void Wireless_OnPowerOff(void *arg) {
    WMCallback *cb = (WMCallback *)arg;
    int s;

    if (cb->errcode == WM_ERRCODE_SUCCESS) {
        s = gWirelessTargetMode;
        switch (s) {
        case WIRELESS_IDLE:
            Wireless_Disable();
            break;
        case WIRELESS_PARENT:
        case WIRELESS_CHILD:
            Wireless_PowerOn();
            break;
        }
        return;
    }
    gWirelessStatus = WIRELESS_ERROR;
}

void Wireless_OnIndication(void *arg) {}

static EmptyInit sEmptyInit;

void Wireless_OnReset(void *arg) {
    WMCallback *cb = (WMCallback *)arg;
    int x;

    if (cb->errcode == WM_ERRCODE_SUCCESS) {
        x = gWirelessTargetMode;
        gWirelessAid = 0;
        switch (x) {
        case WIRELESS_IDLE:
            Wireless_PowerOff();
            return;
        case WIRELESS_PARENT:
            Wireless_ReloadParentParam();
            if (Wireless_SetParentParameter() != 0)
                return;
            gWirelessTargetMode = WIRELESS_IDLE;
            Wireless_Reset();
            return;
        case WIRELESS_CHILD:
            if (Wireless_StartConnect() != 0)
                return;
            gWirelessTargetMode = WIRELESS_IDLE;
            Wireless_Reset();
            return;
        }
    } else {
        gWirelessStatus = WIRELESS_ERROR;
    }
}

void Wireless_OnSetParentParameter(void *arg) {
    WMCallback *cb = (WMCallback *)arg;

    if (cb->errcode == WM_ERRCODE_SUCCESS) {
        switch (gWirelessTargetMode) {
        case WIRELESS_IDLE:
            Wireless_Reset();
            break;
        case WIRELESS_PARENT:
            if (Wireless_StartParent() != 0) {
                return;
            }
            gWirelessTargetMode = WIRELESS_IDLE;
            Wireless_Reset();
            break;
        case WIRELESS_CHILD:
            gWirelessTargetMode = WIRELESS_CHILD;
            Wireless_Reset();
            break;
        }
    } else {
        gWirelessTargetMode = WIRELESS_IDLE;
        Wireless_Reset();
    }
}

void Wireless_OnStartParent(void *arg) {
    WmStartParentCallback *cb = (WmStartParentCallback *)arg;
    int v;

    if (cb->errcode == WM_ERRCODE_SUCCESS) {
        v = cb->state;
        switch (v) {
        case WM_STATECODE_PARENT_START: {
            int sel = gWirelessTargetMode;
            gWirelessAid = 0;
            switch (sel) {
            case 0:
                Wireless_Reset();
                break;
            case WIRELESS_PARENT:
                if (Wireless_StartMP() != 0)
                    return;
                gWirelessTargetMode = WIRELESS_IDLE;
                Wireless_Reset();
                break;
            case WIRELESS_CHILD:
                gWirelessTargetMode = WIRELESS_CHILD;
                Wireless_Reset();
                break;
            }
            break;
        }
        case WM_STATECODE_BEACON_SENT:
            break;
        case WM_STATECODE_CONNECTED: {
            u16 buf[3];
            int matched;
            int cnt;
            u8 *flag_p;
            u16 *item_p;

            matched = 0;
            MI_CpuCopy8(cb->macAddress, buf, LINK_MAC_SIZE);

            flag_p = gDownloadPlayChildAcceptedFromAid1;
            item_p = gDownloadPlayMacAddressesFromAid1[0];
            cnt = 1;
            do {
                if (*flag_p != 0) {
                    if (MacAddress_Equals(buf, item_p) != 0) {
                        u16 idx = cb->aid;
                        MI_CpuCopy8(buf, gPlayerMacAddresses[idx], LINK_MAC_SIZE);
                        matched = 1;
                        break;
                    }
                }
                cnt++;
                flag_p++;
                item_p += 3;
            } while (cnt < LINK_MAX_PLAYERS);

            if (matched != 0) {
                return;
            }
            WM_Disconnect(0, cb->aid);
            break;
        }
        case WM_STATECODE_DISCONNECTED:
            break;
        }
    } else {
        gWirelessTargetMode = WIRELESS_IDLE;
        Wireless_Reset();
    }
}

void Wireless_OnStartConnect(void *arg) {
    WmStartConnectCallback *p = (WmStartConnectCallback *)arg;
    int g;
    if (p->errcode == WM_ERRCODE_SUCCESS) {
        g = gWirelessTargetMode;
        switch (g) {
        case 0:
        case WIRELESS_PARENT:
            Wireless_Reset();
            return;
        case WIRELESS_CHILD:
            switch (p->state) {
            case WM_STATECODE_CONNECTED:
                gWirelessAid = p->aid;
                if (gWirelessStatus == WIRELESS_CHILD)
                    return;
                if (Wireless_StartMP() != 0)
                    return;
                gWirelessTargetMode = WIRELESS_IDLE;
                Wireless_Reset();
                return;
            case WM_STATECODE_DISCONNECTED:
                gWirelessTargetMode = WIRELESS_IDLE;
                if (gWirelessStatus == WIRELESS_STARTING)
                    return;
                Wireless_Reset();
                return;
            case WM_STATECODE_CONNECT_START:
            case WM_STATECODE_BEACON_LOST:
                break;
            default:
                gWirelessTargetMode = WIRELESS_IDLE;
                Wireless_Reset();
                return;
            }
            break;
        default:
            return;
        }
    } else {
        gWirelessTargetMode = WIRELESS_IDLE;
        Wireless_Reset();
    }
}

void Wireless_OnStartMP(void *arg) {
    WMStartMPCallback *cb = (WMStartMPCallback *)arg;
    unsigned short errcode = cb->errcode;
    if (errcode == WM_ERRCODE_SUCCESS) {
        switch (cb->state) {
        case WM_STATECODE_MP_START:
            switch (gWirelessTargetMode) {
            case WIRELESS_IDLE:
                Wireless_Reset();
                return;
            case WIRELESS_PARENT:
            case WIRELESS_CHILD:
                if (Wireless_StartDataSharing() == 0) {
                    gWirelessTargetMode = WIRELESS_IDLE;
                    Wireless_Reset();
                } else {
                    gWirelessStatus = gWirelessTargetMode;
                    WFS_Start();
                }
                return;
            default:
                return;
            }
        case WM_STATECODE_MPEND_IND:
        case WM_STATECODE_MP_IND:
            return;
        default:
            return;
        }
    } else {
        switch (errcode) {
        case WM_ERRCODE_TIMEOUT:
        case WM_ERRCODE_INVALID_POLLBITMAP:
        case WM_ERRCODE_SEND_FAILED:
            return;
        default:
            gWirelessTargetMode = WIRELESS_IDLE;
            Wireless_Reset();
            return;
        }
    }
}

int Wireless_SetEntry(void) {
    if (WMi_SetMPParentFlag(Wireless_OnSetEntry, gWirelessEntryOpen) != WM_ERRCODE_OPERATING) {
        gWirelessStatus = WIRELESS_ERROR;
        return 0;
    }
    return 1;
}

int Wireless_Enable(void) {
    if (WM_Enable(Wireless_OnEnable) != WM_ERRCODE_OPERATING) {
        gWirelessStatus = WIRELESS_ERROR;
        return 0;
    }
    return 1;
}

int Wireless_Disable(void) {
    if (WM_Disable(Wireless_OnDisable) != WM_ERRCODE_OPERATING) {
        gWirelessStatus = WIRELESS_ERROR;
        return 0;
    }
    return 1;
}

int Wireless_PowerOn(void) {
    if (WM_PowerOn(Wireless_OnPowerOn) != WM_ERRCODE_OPERATING) {
        gWirelessStatus = WIRELESS_ERROR;
        return 0;
    }
    return 1;
}

int Wireless_PowerOff(void) {
    if (WM_PowerOff(Wireless_OnPowerOff) != WM_ERRCODE_OPERATING) {
        gWirelessStatus = WIRELESS_ERROR;
        return 0;
    }
    return 1;
}

int Wireless_SetIndicationCallback(void) {
    if (WM_SetIndCallback(Wireless_OnIndication) != WM_ERRCODE_SUCCESS) {
        gWirelessStatus = WIRELESS_ERROR;
        return 0;
    }
    return 1;
}

int Wireless_Reset(void) {
    int r = WM_Reset(Wireless_OnReset);
    WFS_End();
    if (r != WM_ERRCODE_OPERATING) {
        gWirelessStatus = WIRELESS_ERROR;
        return 0;
    }
    return 1;
}

int Wireless_SetParentParameter(void) {
    return WM_SetParentParameter(Wireless_OnSetParentParameter, gWirelessParentParam) == WM_ERRCODE_OPERATING;
}

int Wireless_StartParent(void) {
    return WM_StartParent(Wireless_OnStartParent) == WM_ERRCODE_OPERATING;
}

int Wireless_StartConnect(void) {
    return WM_StartConnect(Wireless_OnStartConnect, gParentBssDesc, 0) == WM_ERRCODE_OPERATING;
}

int Wireless_StartMP(void) {
    unsigned short flag = (unsigned short)(gWirelessParentParam->CS_Flag == 0 ? 1 : 0);
    unsigned short s0 = (unsigned short)gMpSendBufferSize;

    int r = WM_StartMPEx(Wireless_OnStartMP, (u16 *)gMpRecvBuffer, (unsigned short)gMpRecvBufferSize,
                         (u16 *)gMpSendBuffer, s0, flag, 0, 0, 0, 0, 1);

    if (r == WM_ERRCODE_OPERATING) {
    } else {
        return 0;
    }
    return 1;
}

int Wireless_StartDataSharing(void) {
    int flag = (gLinkBufferMode <= 1) ? 1 : 0;
    if (WM_StartDataSharing(gDataSharingInfo, LINK_DATA_SHARING_PORT, LINK_AID_BITMAP_ALL, LINK_DATA_SHARING_LENGTH, flag) != WM_ERRCODE_SUCCESS)
        return 0;
    return 1;
}

void ChannelMeasure_Start(void *sysBuf, ChannelMeasureCallback callback) {
    gChannelMeasureCallback = callback;
    if (gChannelMeasureState != LINK_CM_STATE_IDLE) {
        ChannelMeasure_Report(-LINK_CM_ERR_BUSY);
        return;
    }
    if (WM_Initialize(sysBuf, ChannelMeasure_WmCallback, 1) != WM_ERRCODE_OPERATING) {
        ChannelMeasure_Report(-1);
        return;
    }
    ChannelMeasure_SetState(0);
}

void ChannelMeasure_WmCallback(void *arg) {
    WMCallback *cb = (WMCallback *)arg;

    switch (cb->apiid) {
    case WM_APIID_INITIALIZE:
        if (cb->errcode != WM_ERRCODE_SUCCESS)
            ChannelMeasure_Report(-LINK_CM_ERR_INIT_FAILED);
        else
            ChannelMeasure_Begin();
        break;
    case WM_APIID_MEASURE_CHANNEL:
        ((WMMeasureChannelCallback *)arg)->OnChannelMeasured();
        break;
    case WM_APIID_END:
        ChannelMeasure_SetState(LINK_CM_STATE_IDLE);
        ChannelMeasure_Report(gChannelMeasureOutcome);
        gChannelMeasureCallback = 0;
        break;
    default:
        ChannelMeasure_Report(gChannelMeasureOutcome);
        break;
    }
}

void ChannelMeasure_Begin(void) {
    int r;
    gChannelMeasureOutcome = 0;
    gChannelMeasureBestRatio = LINK_CM_BUSY_RATIO_START;
    r = ChannelMeasure_MeasureNext(1);
    if (r == 1) {
        ChannelMeasure_Finish(-LINK_CM_ERR_NO_CHANNEL);
    } else if (r == LINK_CM_NEXT_REFUSED) {
        ChannelMeasure_Finish(-LINK_CM_ERR_REFUSED);
    } else {
        ChannelMeasure_SetState(1);
    }
}

int ChannelMeasure_MeasureNext(u16 channel) {
    u16 n = channel;
    u16 mask = WM_GetAllowedChannel();
    while (((1 << (n - 1)) & mask) == 0) {
        n++;
        if (n > LINK_MAX_CHANNEL)
            return 1;
    }
    if (WM_MeasureChannel(ChannelMeasure_WmCallback, LINK_MEASURE_CCA_MODE, LINK_MEASURE_ED_THRESHOLD, n, LINK_MEASURE_TIME) != WM_ERRCODE_OPERATING)
        return LINK_CM_NEXT_REFUSED;
    return 0;
}

void WMMeasureChannelCallback::OnChannelMeasured() {
    u16 a, cur, v;
    int r;
    if (this->errcode != WM_ERRCODE_SUCCESS) {
        ChannelMeasure_Finish(-LINK_CM_ERR_MEASURE);
        return;
    }
    a = this->ccaBusyRatio;
    cur = gChannelMeasureBestRatio;
    v = this->channel;
    if (a < cur) {
        gChannelMeasureBestRatio = a;
        gChannelMeasureCandidateCount = 1;
        gChannelMeasureCandidates[0] = v;
    } else if (a == cur) {
        gChannelMeasureCandidates[gChannelMeasureCandidateCount] = v;
        gChannelMeasureCandidateCount++;
    }
    r = ChannelMeasure_MeasureNext((u16)(v + 1));
    if (r == 1) {
        int n = OS_GetTickLo();
        int idx = n % gChannelMeasureCandidateCount;
        gChannelMeasureOutcome = gChannelMeasureCandidates[idx];
        ChannelMeasure_Finish(gChannelMeasureOutcome);
    } else if (r == LINK_CM_NEXT_REFUSED) {
        ChannelMeasure_Finish(-LINK_CM_ERR_REFUSED);
    }
}

void ChannelMeasure_Finish(short v) {
    gChannelMeasureOutcome = v;
    ChannelMeasure_EndWm();
    ChannelMeasure_SetState(LINK_CM_STATE_ENDING);
}

void ChannelMeasure_EndWm(void) {
    if (WM_End(ChannelMeasure_WmCallback) == WM_ERRCODE_OPERATING)
        return;
    OS_Terminate();
}

void ChannelMeasure_SetState(int v) {
    gChannelMeasureState = v;
}

void ChannelMeasure_Report(int x) {
    ChannelMeasureReply reply;
    ChannelMeasureCallback fn = gChannelMeasureCallback;
    if (fn == 0)
        return;
    if (x > 0) {
        reply.result = 0;
        reply.channel = (unsigned short)x;
    } else {
        reply.result = (short)x;
        reply.channel = 0;
    }
    fn(&reply);
}

void Link_OnWfsStateChanged(int state) {
    WFS_GetStatus();
}

void *Link_AllocateOrFree(void *arg, unsigned int size, void *ptr) {
    if (ptr == 0)
        return Memory::Allocate(size, LINK_ALLOC_ALIGN);
    Memory::Deallocate(ptr);
    return 0;
}

void Link_StepWireless(void) {
    s32 timeout;
    s32 synced;
    u16(*mac)[3];
    s32 slot;
    MBUserInfo *user;
    u16 sendStatus;
    PlayerInputRecord *endRec;
    PlayerInputRecord *inRec;
    u16(*peerMac)[3];
    PlayerInputRecord *frameRec;
    s32 frameIdx;
    s32 allReady;
    PlayerInputRecord *anyRec;
    MBUserInfo *info;
    s32 endIdx;
    PlayerInputRecord *verRec;
    s32 anyIdx;
    s32 allEnd;
    s32 peer;
    s32 inIdx;
    PlayerInputRecord *own;
    s32 verIdx;
    s32 aid;
    s32 allIn;
    u8 *hostPkt;
    u8 *pkt;
    u8 chunk;
    s32 anyIn;
    PlayerInputRecord *rdyRec;
    u32 peers;
    s32 rdyIdx;

    if (gLinkNeedsBuffers != 0) {
        Link_AllocateBuffers(2);
        gLinkNeedsBuffers = 0;
    }
    synced = 0;
    timeout = gLinkInitialized != 0 ? LINK_STEP_TIMEOUT : LINK_START_TIMEOUT;
    gLinkStatusFlags |= LINK_STATUS_BUSY;
    gLinkStatusFlags &= (u16)~LINK_STATUS_CHANNEL_MASK;
    gLinkStatusFlags |= (gLinkChannel << 8) & LINK_STATUS_CHANNEL_MASK;
    while (!synced && timeout != 0) {
        if (gProfileExchangeCountdown != 0) {
            if (gLinkStatusFlags & LINK_STATUS_RECEIVED) {
                gProfileExchangeCountdown--;
            }
            if (gProfileExchangeCountdown != 0) {
                if (gProfileExchangeCountdown > LINK_MAX_PLAYERS) {
                    chunk = LINK_MAX_PLAYERS - 1;
                } else {
                    chunk = gProfileExchangeCountdown - 1;
                }
                gLocalInputRecord.flags |= INPUT_RECORD_WAITING;
                MI_CpuCopy8(&gLocalInputRecord.flags, gLinkSendPacket, sizeof(u16));
                MI_CpuCopy8(&chunk, &gLinkSendPacket[0x2], 1);
                MI_CpuCopy8(&gPlayerProfiles[chunk], &gLinkSendPacket[LINK_PKT_PROFILE], LINK_PROFILE_SIZE);
            } else {
                gLocalInputRecord.flags &= (u16)~INPUT_RECORD_WAITING;
            }
        }
        if (gProfileExchangeCountdown == 0) {
            MI_CpuCopy8(&gLocalInputRecord.flags, gLinkSendPacket, sizeof(u16));
            MI_CpuCopy8(&gLocalInputRecord.frame, &gLinkSendPacket[LINK_PKT_FRAME], sizeof(u32));
            MI_CpuCopy8(&gLocalInputRecord.keys, &gLinkSendPacket[LINK_PKT_KEYS], sizeof(u16));
            MI_CpuCopy8(&gLocalInputRecord.touch.x, &gLinkSendPacket[LINK_PKT_TOUCH_X], 1);
            MI_CpuCopy8(&gLocalInputRecord.touch.y, &gLinkSendPacket[LINK_PKT_TOUCH_Y], 1);
            MI_CpuCopy8(&gLocalInputRecord.touch.touch, &gLinkSendPacket[LINK_PKT_TOUCH_DOWN], 1);
            MI_CpuCopy8(&gLocalInputRecord.inputYaw, &gLinkSendPacket[LINK_PKT_INPUT_YAW], sizeof(u16));
            MI_CpuCopy8(&gLinkPostedPlayerCount, &gLinkSendPacket[LINK_PKT_PLAYER_COUNT], 1);
            MI_CpuCopy8(&gOwnerLanguage, &gLinkSendPacket[LINK_PKT_LANGUAGE], 1);
            MI_CpuCopy8(gLocalInputRecord.settings, &gLinkSendPacket[LINK_PKT_SETTINGS], LINK_SETTINGS_SIZE);
        }
        gLinkStatusFlags &= (u16)~LINK_STATUS_RECEIVED;
        switch (Wireless_GetStatus()) {
        case WIRELESS_IDLE:
            if (gLinkMode == LINK_MODE_PARENT) {
                Wireless_StartAsParent();
                WFS_Init(1, 1, &Link_OnWfsStateChanged, &Link_AllocateOrFree, 0);
            } else if (gLinkMode == LINK_MODE_CHILD) {
                Wireless_StartAsChild();
                WFS_Init(0, 1, &Link_OnWfsStateChanged, &Link_AllocateOrFree, 0);
            }
            synced = 0;
            break;
        case WIRELESS_ERROR:
            synced = 0;
            break;
        case WIRELESS_STARTING:
            synced = 0;
            break;
        case WIRELESS_PARENT:
            synced = Wireless_StepDataSharing(gLinkSendPacket, &sendStatus);
            if (synced != 0) {
                gLinkStatusFlags |= LINK_STATUS_RECEIVED | LINK_STATUS_SHARING;
            }
            if (gPlayerInputRecords[0].flags & INPUT_RECORD_LOAD_SIGNAL) {
                synced = 1;
            }
            break;
        case WIRELESS_CHILD:
            if ((gLocalInputRecord.flags & INPUT_RECORD_LOAD_REQUEST) && (gPlayerInputRecords[0].flags & INPUT_RECORD_LOAD_SIGNAL)) {
                synced = 1;
            } else {
                synced = Wireless_StepDataSharing(gLinkSendPacket, &sendStatus);
                if (synced != 0) {
                    gLinkStatusFlags |= LINK_STATUS_RECEIVED | LINK_STATUS_SHARING;
                }
                if (gLocalInputRecord.flags & INPUT_RECORD_LOAD_REQUEST) {
                    synced = 1;
                }
            }
            break;
        default:
            synced = 0;
            break;
        }
        if (gLinkStatusFlags & LINK_STATUS_RECEIVED) {
            gLinkLocalPlayerId = Wireless_GetAid();
            gLinkPresentPlayerCount = 0;
            timeout = LINK_STEP_TIMEOUT;
            hostPkt = (u8 *)Wireless_GetSharedData(0);
            if (hostPkt != 0) {
                MI_CpuCopy8(hostPkt, &gPlayerInputRecords[0].flags, sizeof(u16));
                if (gPlayerInputRecords[0].flags & INPUT_RECORD_PRESENT) {
                    if (gPlayerInputRecords[0].flags & INPUT_RECORD_WAITING) {
                        if (gLinkLocalPlayerId != 0) {
                            MI_CpuCopy8(hostPkt + LINK_PKT_PROFILE_INDEX, &chunk, 1);
                            switch (chunk) {
                            default:
                                break;
                            case 0:
                                gLocalInputRecord.flags &= (u16)~INPUT_RECORD_WAITING;
                                MI_CpuClear8(&gPlayerProfiles[0], LINK_PROFILE_SIZE);
                                MI_CpuCopy8(hostPkt + LINK_PKT_PROFILE, &gPlayerProfiles[0], LINK_PROFILE_SIZE);
                                break;
                            case 1:
                                MI_CpuClear8(&gPlayerProfiles[1], LINK_PROFILE_SIZE);
                                MI_CpuCopy8(hostPkt + LINK_PKT_PROFILE, &gPlayerProfiles[1], LINK_PROFILE_SIZE);
                                break;
                            case 2:
                                MI_CpuClear8(&gPlayerProfiles[2], LINK_PROFILE_SIZE);
                                MI_CpuCopy8(hostPkt + LINK_PKT_PROFILE, &gPlayerProfiles[2], LINK_PROFILE_SIZE);
                                break;
                            case 3:
                                MI_CpuClear8(&gPlayerProfiles[3], LINK_PROFILE_SIZE);
                                MI_CpuCopy8(hostPkt + LINK_PKT_PROFILE, &gPlayerProfiles[3], LINK_PROFILE_SIZE);
                                break;
                            }
                        }
                        synced = 0;
                    } else {
                        for (aid = 0; aid < LINK_MAX_PLAYERS; aid++) {
                            pkt = (u8 *)Wireless_GetSharedData(aid);
                            MI_CpuClear8(&gPlayerInputRecords[aid], sizeof(PlayerInputRecord));
                            if (pkt != 0) {
                                MI_CpuCopy8(pkt, &gPlayerInputRecords[aid].flags, sizeof(u16));
                                if (gPlayerInputRecords[aid].flags & INPUT_RECORD_PRESENT) {
                                    gLinkPresentPlayerCount++;
                                    MI_CpuCopy8(pkt + LINK_PKT_FRAME, &gPlayerInputRecords[aid].frame, sizeof(u32));
                                    MI_CpuCopy8(pkt + LINK_PKT_KEYS, &gPlayerInputRecords[aid].keys, sizeof(u16));
                                    MI_CpuCopy8(pkt + LINK_PKT_TOUCH_X, &gPlayerInputRecords[aid].touch.x, 1);
                                    MI_CpuCopy8(pkt + LINK_PKT_TOUCH_Y, &gPlayerInputRecords[aid].touch.y, 1);
                                    MI_CpuCopy8(pkt + LINK_PKT_TOUCH_DOWN, &gPlayerInputRecords[aid].touch.touch, 1);
                                    MI_CpuCopy8(pkt + LINK_PKT_INPUT_YAW, &gPlayerInputRecords[aid].inputYaw, sizeof(u16));
                                    MI_CpuCopy8(pkt + LINK_PKT_SETTINGS, gPlayerInputRecords[aid].settings, LINK_SETTINGS_SIZE);
                                    if ((gLinkLocalPlayerId != 0) && (aid == 0)) {
                                        MI_CpuCopy8(pkt + LINK_PKT_PLAYER_COUNT, &gLinkPostedPlayerCount, 1);
                                        MI_CpuCopy8(pkt + LINK_PKT_LANGUAGE, &gOwnerLanguage, 1);
                                    }
                                }
                            }
                        }
                        if (gPlayerInputRecords[gLinkLocalPlayerId].flags & INPUT_RECORD_PRESENT) {
                            if (gLinkLocalPlayerId == 0) {
                                if (gProfileExchangeCountdown == 0) {
                                    peers = gLinkPresentPlayerCount;
                                    if (peers > 1) {
                                        allReady = 1;
                                        for (rdyRec = &gPlayerInputRecords[1], rdyIdx = 1; rdyIdx < LINK_MAX_PLAYERS;
                                             rdyRec++, rdyIdx++) {
                                            if ((rdyRec->flags & INPUT_RECORD_PRESENT) && !(rdyRec->flags & INPUT_RECORD_WAITING)) {
                                                allReady = 0;
                                                break;
                                            }
                                        }
                                        if ((allReady != 0) && (peers > 1)) {
                                            gProfileExchangeCountdown = LINK_PROFILE_EXCHANGE_STEPS;
                                            for (slot = 1, mac = &gPlayerMacAddresses[1],
                                                user = &gPlayerProfiles[1];
                                                 slot < LINK_MAX_PLAYERS; mac++, user++, slot++) {
                                                if (MacAddress_IsZero(*mac) == 0) {
                                                    for (peerMac = gDownloadPlayMacAddressesFromAid1,
                                                        info = &gDownloadPlayProfiles[1], peer = 1;
                                                         peer < LINK_MAX_PLAYERS; peerMac++, info++, peer++) {
                                                        if (MacAddress_Equals(*mac, *peerMac) != 0) {
                                                            MI_CpuCopy8(info, user, LINK_PROFILE_SIZE);
                                                        }
                                                    }
                                                }
                                            }
                                        }
                                    }
                                }
                                if (gLinkPresentPlayerCount > 1) {
                                    allIn = 1;
                                    for (inRec = &gPlayerInputRecords[1], inIdx = 1; inIdx < LINK_MAX_PLAYERS;
                                         inRec++, inIdx++) {
                                        if ((inRec->flags & INPUT_RECORD_PRESENT) && !(inRec->flags & INPUT_RECORD_LOAD_REQUEST)) {
                                            allIn = 0;
                                            break;
                                        }
                                    }
                                    if ((allIn != 0) && !(gPlayerInputRecords[0].flags & INPUT_RECORD_LOAD_SIGNAL) &&
                                        !(gLocalInputRecord.flags & INPUT_RECORD_LOAD_SIGNAL)) {
                                        if (gLinkPresentPlayerCount > 2) {
                                            WFS_EnableSync(WFS_GetCurrentBitmap());
                                        }
                                        gWirelessEntryOpen = 0;
                                        while (Wireless_SetEntry() != 1) {
                                        }
                                        gLocalInputRecord.flags |= INPUT_RECORD_LOAD_SIGNAL;
                                    }
                                    anyIn = 0;
                                    for (anyRec = &gPlayerInputRecords[1], anyIdx = 1; anyIdx < LINK_MAX_PLAYERS;
                                         anyRec++, anyIdx++) {
                                        if ((anyRec->flags & INPUT_RECORD_PRESENT) && (anyRec->flags & INPUT_RECORD_LOAD_REQUEST)) {
                                            anyIn = 1;
                                            break;
                                        }
                                    }
                                    if ((anyIn == 0) && (gPlayerInputRecords[0].flags & INPUT_RECORD_LOAD_SIGNAL) &&
                                        (gLocalInputRecord.flags & INPUT_RECORD_LOAD_SIGNAL)) {
                                        gWirelessEntryOpen = 1;
                                        while (Wireless_SetEntry() != 1) {
                                        }
                                        gLocalInputRecord.flags &= (u16)~INPUT_RECORD_LOAD_SIGNAL;
                                    }
                                }
                            }
                            for (frameRec = gPlayerInputRecords, frameIdx = 0; frameIdx < LINK_MAX_PLAYERS;
                                 frameRec++, frameIdx++) {
                                if ((frameRec->flags & INPUT_RECORD_PRESENT) &&
                                    (frameRec->frame != gPlayerInputRecords[gLinkLocalPlayerId].frame)) {
                                    gLocalInputRecord.frame = gPlayerInputRecords[0].frame;
                                    gLinkStatusFlags |= LINK_STATUS_FRAME_MISMATCH;
                                    if (gLinkResyncCountdown == 0) {
                                        synced = 0;
                                    }
                                    break;
                                }
                            }
                        } else {
                            synced = 0;
                        }
                    }
                } else {
                    synced = 0;
                }
            } else {
                synced = 0;
            }
        }
        if (timeout != 0) {
            timeout--;
        }
        if (synced == 0) {
            WaitForVBlank_Veneer();
            if (gLinkStatusFlags & LINK_STATUS_RECEIVED) {
                WaitForVBlank_Veneer();
            }
        }
    }
    gLinkStatusFlags &= (u16)~LINK_STATUS_BUSY;
    if (timeout != 0) {
        own = &gPlayerInputRecords[gLinkLocalPlayerId];
        for (verIdx = 0, verRec = gPlayerInputRecords; verIdx < LINK_MAX_PLAYERS; verIdx++, verRec++) {
            if (verRec->flags & INPUT_RECORD_PRESENT) {
                if (verRec->settings[LINK_BYTE_SYNC_POSITION] !=
                    own->settings[LINK_BYTE_SYNC_POSITION]) {
                    gLinkStatusFlags |= LINK_STATUS_POSITION_DESYNC;
                    break;
                } else if (verRec->settings[LINK_BYTE_SYNC_WINGS] !=
                           own->settings[LINK_BYTE_SYNC_WINGS]) {
                    gLinkStatusFlags |= LINK_STATUS_WINGS_DESYNC;
                    break;
                }
            }
        }
        if ((gPlayerInputRecords[0].flags & INPUT_RECORD_LOAD_SIGNAL) || (gLocalInputRecord.flags & INPUT_RECORD_LOAD_REQUEST)) {
            gLinkResyncCountdown = LINK_RESYNC_FRAMES;
        }
        if (gLinkResyncCountdown != 0) {
            gLinkStatusFlags &= (u16)~(LINK_STATUS_ERRORS | LINK_STATUS_FRAME_MISMATCH);
            gLocalInputRecord.settings[LINK_BYTE_SYNC_POSITION] = 0;
            gLocalInputRecord.settings[LINK_BYTE_SYNC_WINGS] = 0;
            gLinkHandshakePassed = 0;
            gLocalInputRecord.flags &= (u16)~INPUT_RECORD_HANDSHAKE;
            gLinkResyncCountdown--;
        }
        if (gLinkResyncCountdown != 0) {
            return;
        }
        allEnd = 1;
        for (endIdx = 0, endRec = gPlayerInputRecords; endIdx < LINK_MAX_PLAYERS; endIdx++, endRec++) {
            if ((endRec->flags & INPUT_RECORD_PRESENT) && !(endRec->flags & INPUT_RECORD_HANDSHAKE)) {
                allEnd = 0;
                break;
            }
        }
        if (!(gLocalInputRecord.flags & INPUT_RECORD_HANDSHAKE)) {
            return;
        }
        if (allEnd == 0) {
            return;
        }
        gLocalInputRecord.flags &= (u16)~INPUT_RECORD_HANDSHAKE;
        gLinkHandshakePassed = 1;
        return;
    }
    gLinkMode = LINK_MODE_LOCAL;
    gLinkStatusFlags |= LINK_STATUS_FAILED;
}

void Link_OnParentStateChanged(u16 aid, u32 status, void *arg) {
    switch (status) {
    case MB_COMM_PSTATE_NONE:
    case MB_COMM_PSTATE_INIT_COMPLETE:
        break;
    case MB_COMM_PSTATE_CONNECTED:
        if (aid >= LINK_MAX_PLAYERS)
            return;
        if (arg == 0)
            return;
        MI_CpuCopy8(((WmStartParentCallback *)arg)->macAddress, gDownloadPlayMacAddresses[aid], LINK_MAC_SIZE);
        break;
    case MB_COMM_PSTATE_DISCONNECTED:
    case MB_COMM_PSTATE_KICKED:
    case MB_COMM_PSTATE_REQ_ACCEPTED:
    case MB_COMM_PSTATE_SEND_PROCEED:
    case MB_COMM_PSTATE_SEND_COMPLETE:
    case MB_COMM_PSTATE_BOOT_REQUEST:
    case MB_COMM_PSTATE_BOOT_STARTABLE:
    case MB_COMM_PSTATE_REQUESTED:
    case MB_COMM_PSTATE_MEMBER_FULL:
        break;
    case MB_COMM_PSTATE_END:
        gDownloadPlayWaitReleased = 1;
        break;
    case MB_COMM_PSTATE_ERROR:
    case MB_COMM_PSTATE_WAIT_TO_SEND:
        break;
    }
}

void Link_OnChannelMeasured(ChannelMeasureReply *reply) {
    if (reply->result != 0)
        return;
    gLinkChannel = reply->channel;
    gChannelMeasureDone = 1;
}

void Link_StepDownloadPlayParent(void) {
    if (gDownloadPlayStopRequest != 0 && gDownloadPlayParentStep == LINK_DLP_STEP_COLLECT_PROFILES) {
        gDownloadPlayParentStep = LINK_DLP_STEP_SHUT_DOWN;
    }
    if (gDownloadPlayParentStep > LINK_DLP_STEP_COLLECT_PROFILES && gDownloadPlayParentStep < LINK_DLP_STEP_SHUT_DOWN &&
        (gLinkPostedPlayerCount != (u8)(MB_CommGetChildrenNumber() + 1) ||
         (u32)MB_CommGetChildrenNumber() < 1)) {
        gDownloadPlayStopRequest = 1;
        gDownloadPlayParentStep = LINK_DLP_STEP_SHUT_DOWN;
        gLinkStatusFlags |= LINK_STATUS_PLAYERS_CHANGED;
    }

    switch (gDownloadPlayParentStep) {
    case LINK_DLP_STEP_MEASURE_CHANNELS: {
        void *ptr = Memory::Allocate(LINK_MB_WORK_SIZE, LINK_ALLOC_ALIGN);
        gMbWorkBuffer = ptr;
        gChannelMeasureDone = 0;
        ChannelMeasure_Start(ptr, Link_OnChannelMeasured);
        gDownloadPlayParentStep += 1;
        gLinkStatusFlags &= (u16)~LINK_STATUS_PLAYERS_CHANGED;
        break;
    }

    case LINK_DLP_STEP_WAIT_CHANNELS:
        if (gChannelMeasureDone != 0) {
            gDownloadPlayParentStep += 1;
        }
        break;

    case LINK_DLP_STEP_START_PARENT: {
        void *p;
        int size;
        gParentTgid = (u16)OS_GetTickLo();
        MB_Init(gMbWorkBuffer, gDownloadPlayProfiles, gLinkParentParamTemplate.ggid[0], gLinkParentParamTemplate.ggid[1],
                gParentTgid, 1);
        MB_SetParentCommParam(LINK_MB_PARENT_SIZE, LINK_MB_CHILD_SIZE, LINK_MB_MAX_CHILDREN);
        MB_CommSetParentStateCallback(Link_OnParentStateChanged);
        MB_StartParent(gLinkChannel);
        size = MB_GetSegmentLength(0);
        p = Memory::Allocate(size, LINK_ALLOC_ALIGN);
        gMbSegmentBuffer = p;
        if (MB_ReadSegment(0, p, size) != 0) {
            MB_RegisterFile(&gLinkGameRegistry, gMbSegmentBuffer);
        }
        gDownloadPlayWaitReleased = 0;
        gDownloadPlayParentStep += 1;
        break;
    }

    case LINK_DLP_STEP_COLLECT_PROFILES: {
        int cnt2;
        int i2;
        u8 *p9;
        MBUserInfo *profile;
        const MBUserInfo *found;
        u8 *pIdx;
        MBUserInfo *childProfile;
        int idx;
        MBCommResponseRequestType sel1;
        int oneVal;

        cnt2 = 1;
        i2 = cnt2;
        p9 = gDownloadPlayChildAcceptedFromAid1;
        profile = &gDownloadPlayProfiles[1];

        gLinkStatusFlags |= 0x9000;
        gLinkPostedPlayerCount = cnt2;
        do {
            *p9 = 0;
            MI_CpuClear8(profile, LINK_PROFILE_SIZE);
            i2 += 1;
            p9 += 1;
            profile++;
        } while (i2 < LINK_MAX_PLAYERS);

        WM_ReadStatus(&gWmStatus);

        pIdx = gDownloadPlayChildAcceptedFromAid1;
        childProfile = &gDownloadPlayProfiles[1];
        idx = 1;
        sel1 = MB_COMM_RESPONSE_REQUEST_ACCEPT;
        oneVal = idx;
        do {
            found = MB_CommGetChildUser(idx);
            if (found != 0 && ((gWmStatus.child_bitmap >> idx) & 1)) {
                if (idx < LINK_MAX_PLAYERS) {
                    if (MB_CommGetParentState(idx) == MB_COMM_PSTATE_REQUESTED) {
                        MB_CommResponseRequest(idx, sel1);
                    } else if (MB_CommGetParentState(idx) == MB_COMM_PSTATE_WAIT_TO_SEND) {
                        cnt2 += 1;
                    }
                    *pIdx = oneVal;
                    MI_CpuCopy8(found, childProfile, LINK_PROFILE_SIZE);
                    gLinkPostedPlayerCount += 1;
                } else if (MB_CommGetParentState(idx) == MB_COMM_PSTATE_REQUESTED) {
                    MB_CommResponseRequest(idx, MB_COMM_RESPONSE_REQUEST_KICK);
                }
            }
            idx += 1;
            pIdx += 1;
            childProfile++;
        } while (idx < LINK_MB_AIDS_MAX + 1);

        if (gDownloadPlayWaitReleased != 0 && gLinkPostedPlayerCount == cnt2) {
            if ((u32)gLinkPostedPlayerCount > 1U) {
                u8 j;
                u8 cnt;
                int result;
                MBCommResponseRequestType sel2;
                cnt = 0;
                j = 1;
                sel2 = MB_COMM_RESPONSE_REQUEST_DOWNLOAD;
                do {
                    if (MB_CommResponseRequest(j, sel2) == 1) {
                        cnt = (u8)(cnt + 1);
                    }
                    j = (u8)(j + 1);
                } while ((u32)j <= LINK_MB_AIDS_MAX);
                result = cnt != 0;
            }
            gDownloadPlayParentStep += 1;
        }
        break;
    }

    case LINK_DLP_STEP_WAIT_ACCEPTED: {
        int ok = 1;
        u8 *p = gDownloadPlayChildAcceptedFromAid1;
        int k = 1;
        do {
            if (*p != 0 && MB_CommIsBootable(k) != 1) {
                ok = 0;
            }
            k += 1;
            p += 1;
        } while (k < LINK_MAX_PLAYERS);
        if (ok != 0) {
            gDownloadPlayParentStep += 1;
            gDownloadPlayUnusedStep = 0;
            gDownloadPlayAllBootable = 1;
        }
        break;
    }

    case LINK_DLP_STEP_REQUEST_BOOT:
        if ((u32)gLinkPostedPlayerCount > 1U) {
            int result;
            do {
                u8 m;
                u8 cnt;
                cnt = 0;
                m = 1;
                do {
                    if (MB_CommResponseRequest(m, MB_COMM_RESPONSE_REQUEST_BOOT) == 1) {
                        cnt = (u8)(cnt + 1);
                    }
                    m = (u8)(m + 1);
                } while ((u32)m <= LINK_MB_AIDS_MAX);
                result = cnt != 0;
            } while (result == 0);
        }
        gDownloadPlayParentStep += 1;
        break;

    case LINK_DLP_STEP_SHUT_DOWN:
        gDownloadPlayWaitReleased = 0;
        gLinkStatusFlags &= 0x6FFF;
        MB_End();
        gDownloadPlayParentStep += 1;
        break;

    case LINK_DLP_STEP_WAIT_RELEASE:
        if (gDownloadPlayWaitReleased != 0) {
            gDownloadPlayParentStep += 1;
        }
        break;

    default:
        gDownloadPlayParentStep = 0;
        gLinkMode = LINK_MODE_LOCAL;
        Memory::Deallocate(gMbWorkBuffer);
        Memory::Deallocate(gMbSegmentBuffer);
        if (gDownloadPlayStopRequest != 0) {
            u8 *p9d = gDownloadPlayChildAcceptedFromAid1;
            MBUserInfo *profile = &gDownloadPlayProfiles[1];
            u16(*pbe)[3] = gDownloadPlayMacAddressesFromAid1;
            int sl;
            gDownloadPlayStopRequest = 0;
            gLinkPostedPlayerCount = 0;
            sl = 1;
            do {
                *p9d = 0;
                MI_CpuClear8(profile, LINK_PROFILE_SIZE);
                MI_CpuClear8(pbe, LINK_MAC_SIZE);
                sl += 1;
                p9d += 1;
                profile++;
                pbe += 1;
            } while (sl < LINK_MAX_PLAYERS);
        }
        break;
    }

    {
        u8 *src = (u8 *)&gLocalInputRecord;
        u8 *dst = (u8 *)gPlayerInputRecords;
        int i;

        gLinkStatusFlags &= (u16)~LINK_STATUS_CHANNEL_MASK;
        gLinkStatusFlags |= (gLinkChannel << 8) & LINK_STATUS_CHANNEL_MASK;
        gPlayerInputRecords[0].flags = gPlayerInputRecords[1].flags = gPlayerInputRecords[2].flags =
            gPlayerInputRecords[3].flags = gLocalInputRecord.flags;
        gPlayerInputRecords[0].keys = gPlayerInputRecords[1].keys = gPlayerInputRecords[2].keys =
            gPlayerInputRecords[3].keys = gLocalInputRecord.keys;
        gPlayerInputRecords[0].touch = gPlayerInputRecords[1].touch = gPlayerInputRecords[2].touch =
            gPlayerInputRecords[3].touch = gLocalInputRecord.touch;
        gPlayerInputRecords[0].inputYaw = gPlayerInputRecords[1].inputYaw = gPlayerInputRecords[2].inputYaw =
            gPlayerInputRecords[3].inputYaw = gLocalInputRecord.inputYaw;
        for (i = 0; i < LINK_SETTINGS_SIZE; i++) {
            dst[LINK_RECORD_SETTINGS] = dst[LINK_RECORD_SETTINGS + LINK_RECORD_SIZE] = dst[LINK_RECORD_SETTINGS + 2 * LINK_RECORD_SIZE] = dst[LINK_RECORD_SETTINGS + 3 * LINK_RECORD_SIZE] = src[LINK_RECORD_SETTINGS];
            src++;
            dst++;
        }
    }
}

void Link_StepLocal(void) {
    int i;

    gLocalInputRecord.flags &= (u16)~INPUT_RECORD_PRESENT;
    gPlayerInputRecords[0].flags = gPlayerInputRecords[1].flags = gPlayerInputRecords[2].flags =
        gPlayerInputRecords[3].flags = gLocalInputRecord.flags;
    gPlayerInputRecords[0].keys = gPlayerInputRecords[1].keys = gPlayerInputRecords[2].keys = gPlayerInputRecords[3].keys =
        gLocalInputRecord.keys;
    gPlayerInputRecords[0].touch = gPlayerInputRecords[1].touch = gPlayerInputRecords[2].touch =
        gPlayerInputRecords[3].touch = gLocalInputRecord.touch;
    gPlayerInputRecords[0].inputYaw = gPlayerInputRecords[1].inputYaw = gPlayerInputRecords[2].inputYaw =
        gPlayerInputRecords[3].inputYaw = gLocalInputRecord.inputYaw;
    for (i = 0; i < LINK_SETTINGS_SIZE; i++) {
        gPlayerInputRecords[0].settings[i] = gPlayerInputRecords[1].settings[i] = gPlayerInputRecords[2].settings[i] =
            gPlayerInputRecords[3].settings[i] = gLocalInputRecord.settings[i];
    }
}

void Link_Step(void) {
    TPData sample;
    u8 sel;

    gLocalInputRecord.keys = PAD_Read();

    ReadTouchPanel(&sample);

    gLocalInputRecord.touch.x = sample.x;
    gLocalInputRecord.touch.y = sample.y;
    gLocalInputRecord.touch.touch = sample.touch;
    gLocalInputRecord.touch.validity = sample.validity;
    gLocalInputRecord.flags |= INPUT_RECORD_PRESENT;

    sel = gLinkMode;
    switch (sel) {
    case 1:
        Link_StepWireless();
        break;
    case LINK_MODE_CHILD:
        Link_StepWireless();
        break;
    case LINK_MODE_DOWNLOAD_PLAY_PARENT:
        Link_StepDownloadPlayParent();
        break;
    default:
        gLinkMode = LINK_MODE_LOCAL;
    case 0:
        Link_StepLocal();
        break;
    }

    gLocalInputRecord.frame += 1;

    if (gLinkMode == LINK_MODE_LOCAL) {
        switch (gPrevLinkMode) {
        default:
        case 0:
        case LINK_MODE_DOWNLOAD_PLAY_PARENT:
            break;
        case 1:
        case LINK_MODE_CHILD:
            gLinkStatusFlags &= (u16)~LINK_STATUS_SHARING;
            Wireless_Shutdown();
            gLinkPresentPlayerCount = 1;
            gLinkLocalPlayerId = 0;
            break;
        }
    }

    gPrevLinkMode = gLinkMode;
}

typedef struct {
    u8 language;
    u8 favoriteColor;
    u8 birthday[2];
    u16 nickName[10];
    u16 nickNameLength;
    u16 comment[26];
    u16 commentLength;
} OwnerInfo;

void Link_Init(void *parentParam, const void *gameRegistry) {
    OwnerInfo buf;

    gLinkInitialized = 0;
    MI_CpuCopy8(parentParam, &gLinkParentParamTemplate, sizeof(WMParentParam));
    MI_CpuCopy8(gameRegistry, &gLinkGameRegistry, sizeof(MBGameRegistry));
    MI_CpuClear8(&gLocalInputRecord, sizeof(gLocalInputRecord));
    MI_CpuClear8(gDownloadPlayMacAddresses, sizeof(gDownloadPlayMacAddresses));
    MI_CpuClear8(gPlayerMacAddresses, sizeof(gPlayerMacAddresses));
    MI_CpuClear8(gDownloadPlayProfiles, sizeof(gDownloadPlayProfiles));
    MI_CpuClear8(gPlayerProfiles, sizeof(gPlayerProfiles));
    MI_CpuClear8(gPlayerInputRecords, sizeof(gPlayerInputRecords));
    gLinkPostedPlayerCount = 0;
    gLinkStatusFlags = 0;
    gLinkHandshakePassed = 0;
    gLinkChannel = 0;
    gLinkPresentPlayerCount = 1;
    gLinkLocalPlayerId = 0;
    gLinkMode = LINK_MODE_LOCAL;
    if (MB_IsMultiBootChild()) {
        int count;

        gLinkMode = LINK_MODE_CHILD;
        count = LINK_START_TIMEOUT;
        while (!(WFS_GetStatus() == WFS_STATE_READY && gLinkPresentPlayerCount == gLinkPostedPlayerCount && gLinkPostedPlayerCount != 0) &&
               count != 0) {
            gLinkStatusFlags |= LINK_STATUS_BUSY;
            WaitForVBlank_Veneer();
            Link_Step();
            count--;
        }
        if (count == 0) {
            gLinkStatusFlags |= LINK_STATUS_FAILED;
            Wireless_Shutdown();
            OS_SleepThread(0);
        }

        count = LINK_WAIT_TIMEOUT;
        gLocalInputRecord.flags |= INPUT_RECORD_WAITING;
        while ((gLocalInputRecord.flags & INPUT_RECORD_WAITING) && count != 0) {
            gLinkStatusFlags |= LINK_STATUS_BUSY;
            WaitForVBlank_Veneer();
            Link_Step();
            count--;
        }
        if (count == 0) {
            gLinkStatusFlags |= LINK_STATUS_FAILED;
            Wireless_Shutdown();
            OS_SleepThread(0);
        }

        Link_ClearHandshakeLatch();
        count = LINK_WAIT_TIMEOUT;
        while (Link_PollHandshake() == 0 && count != 0) {
            gLinkStatusFlags |= LINK_STATUS_BUSY;
            WaitForVBlank_Veneer();
            Link_Step();
            count--;
        }
        if (count == 0) {
            gLinkStatusFlags |= LINK_STATUS_FAILED;
            Wireless_Shutdown();
            OS_SleepThread(0);
        }

        Link_RaiseLoadRequest();
        count = LINK_WAIT_TIMEOUT;
        while (Link_IsLoadSignalRaised() == 0 && count != 0) {
            gLinkStatusFlags |= LINK_STATUS_BUSY;
            WaitForVBlank_Veneer();
            Link_Step();
            count--;
        }
        if (count == 0) {
            gLinkStatusFlags |= LINK_STATUS_FAILED;
            Wireless_Shutdown();
            OS_SleepThread(0);
        }
    } else {
        OS_GetOwnerInfo(&buf);
        MI_CpuClear8(&gDownloadPlayProfiles[0], LINK_PROFILE_SIZE);
        gDownloadPlayProfiles[0].favoriteColor = buf.favoriteColor;
        gDownloadPlayProfiles[0].nameLength = buf.nickNameLength;
        gPlayerProfiles[0].favoriteColor = gDownloadPlayProfiles[0].favoriteColor;
        gDownloadPlayProfiles[0].playerNo = 0;
        gPlayerProfiles[0].playerNo = gDownloadPlayProfiles[0].playerNo;
        gPlayerProfiles[0].nameLength = gDownloadPlayProfiles[0].nameLength;
        MI_CpuCopy8(buf.nickName, gDownloadPlayProfiles[0].name, buf.nickNameLength * 2);
        MI_CpuCopy8(buf.nickName, gPlayerProfiles[0].name, buf.nickNameLength * 2);
        gOwnerLanguage = buf.language;
        OS_GetMacAddress(gDownloadPlayMacAddresses[0]);
        OS_GetMacAddress(gPlayerMacAddresses);
    }
    gLinkInitialized = 1;
}

unsigned char GetLinkByte(int player, int byte) {
    return gPlayerInputRecords[player].settings[byte];
}

void SetLinkByte(int byte, int value) {
    gLocalInputRecord.settings[byte] = value;
}

short GetAngleToCamera(int i) {
    return gPlayerInputRecords[i].inputYaw;
}

void Link_SetPlayerInputYaw(int idx, unsigned short val) {
    gPlayerInputRecords[idx].inputYaw = val;
}

void Link_SetLocalInputYaw(int v) {
    gLocalInputRecord.inputYaw = v;
}

unsigned short Link_GetPlayerKeys(int idx) {
    return gPlayerInputRecords[idx].keys;
}

u32 Link_GetFrameCounter(void) {
    return gLocalInputRecord.frame;
}

TPData *Link_GetPlayerTouch(int idx) {
    return &gPlayerInputRecords[idx].touch;
}

int Link_GetPresentPlayerCount(void) {
    return gLinkPresentPlayerCount;
}

int GetLocalPlayerId(void) {
    return gLinkLocalPlayerId;
}

unsigned short GetLinkStatus(unsigned short mask) {
    return gLinkStatusFlags & mask;
}

void ClearLinkErrors(void) {
    gLinkStatusFlags &= (u16)~(LINK_STATUS_ERRORS | LINK_STATUS_FRAME_MISMATCH);
    gLocalInputRecord.settings[LINK_BYTE_SYNC_POSITION] = 0;
    gLocalInputRecord.settings[LINK_BYTE_SYNC_WINGS] = 0;
}

int Link_GetMode(void) {
    return gLinkMode;
}

void Link_SetMode(int v) {
    gLinkMode = v;
}

int Link_GetSignalLevel(void) {
    if ((gLinkStatusFlags & LINK_STATUS_SHARING) == 0)
        return 0;
    return WM_GetLinkLevel();
}

int Link_IsHost(void) {
    if (MB_IsMultiBootChild())
        return 0;
    return gLinkLocalPlayerId == 0;
}

int Link_IsNotHost(void) {
    if (MB_IsMultiBootChild())
        return 1;
    return gLinkLocalPlayerId != 0;
}

int Link_IsPlayerPresent(int i) {
    return (gPlayerInputRecords[i].flags & INPUT_RECORD_PRESENT) != 0;
}

void Link_DropLoadRequest(void) {
    gLocalInputRecord.flags &= (u16)~INPUT_RECORD_LOAD_REQUEST;
}

void Link_RaiseLoadRequest(void) {
    gLocalInputRecord.flags |= INPUT_RECORD_LOAD_REQUEST;
}

int Link_IsLoadSignalRaised(void) {
    return (gPlayerInputRecords[0].flags & INPUT_RECORD_LOAD_SIGNAL) != 0;
}

void Link_ReleaseDownloadPlayWait(void) {
    gDownloadPlayWaitReleased = 1;
}

void Link_RequestDownloadPlayStop(void) {
    gDownloadPlayStopRequest = 1;
}

MBUserInfo *Link_GetPlayerProfile(int idx) {
    if (gLinkMode == LINK_MODE_DOWNLOAD_PLAY_PARENT)
        return &gDownloadPlayProfiles[idx];
    return &gPlayerProfiles[idx];
}

int Link_GetPostedPlayerCount(void) {
    return gLinkPostedPlayerCount;
}

int GetOwnerLanguage(void) {
    return gOwnerLanguage;
}

void Link_RaiseHandshakeFlag(void) {
    gLocalInputRecord.flags |= INPUT_RECORD_HANDSHAKE;
}

void Link_ClearHandshakeLatch(void) {
    gLinkHandshakePassed = 0;
}

int Link_PollHandshake(void) {
    gLocalInputRecord.flags |= INPUT_RECORD_HANDSHAKE;
    if (gLinkHandshakePassed != 0) {
        gLinkHandshakePassed = 0;
        return 1;
    }
    return 0;
}

int Link_CheckFileResult(int arg) {
    if (arg != 0)
        return 1;
    gLinkStatusFlags |= LINK_STATUS_FILE_READ_FAILED;
    return MB_IsMultiBootChild() != 0;
}

int Link_HasFileReadFailed(void) {
    return (gLinkStatusFlags & LINK_STATUS_FILE_READ_FAILED) != 0;
}
}
