//cpp
#include "types.h"
#include "private/mb_views.h"
#include "nitro/mi/memory.h"
#include "private/player_input_record.h"
#include "LinkSettings.h"
#include "Link.h"
#include "nitro/mb/mb.h"
#include "private/wm_views.h"
#include "private/arm9_a0f90_channel_measure.h"
#include "Memory.h"
#include "private/fs_views.h"
#include "nitro/fs/archive.h"
#include "nitro/wm/wm_api.h"
#include "nitro/pad/pad.h"
#include "nitro/spi/tp.h"
#include "nitro/os/thread.h"
#include "nitro/os/tick.h"
#include "nitro/wm/wm.h"
#include "private/arm9_a1fc0_file_share.h"
#include "nitro/os/cache.h"
#include "nitro/os/printf.h"
#include "nitro/os/system.h"
#include "nitro/fs/file.h"
#include "nitro/card/card_rom.h"
#include "private/file_share_alloc.h"
#include "nitro/fs/overlay.h"
#include "private/arm9_wbt.h"
#include "nitro/hw/registers.h"
#include "nitro/os/interrupt.h"
#include "WmWork.h"

#define TICK_PRESCALER           64ULL  /* system-clock cycles per OS tick (timer 0 prescaler) */
#define MILLIS_PER_SECOND        1000
#define WFS_TASK_THREAD_PRIORITY 0xf    /* WFSi_TaskThread's OS priority */
#define WFS_SEND_ALL_AIDS        0xffff /* the destination aid bitmap of WM_SetMPDataToPort: every aid */
#define WFS_WAKEUP_CARD_FRAMES   0x3c   /* WFSi_ForceWakeupCard runs every this many WFSi_OnParentSystemCallback calls */
#define WFS_PAGE_ALIGN           0x200  /* a refilled page starts at a multiple of this file offset */
#define WFS_PACKET_OVERHEAD      0xe    /* bytes the WBT packet adds to the peer's announced payload size */
#define WFS_TABLE_BLOCK_ID       0x20000 /* the WBT block id the ROM table (gWfsWork.table) is registered under */
#define WFS_NUM_NODES            3      /* WFSiFileList nodes in the parent's free list */
#define WFS_PARENT_PACKET_SIZE   0x200  /* the parent starts sharing with this packet size */
#define WFS_CHILD_INIT_PACKET_SIZE 0x80 /* parent_packet_size while the child reallocates its first bitmap */
#define WFS_MAX_FILE_SIZE        0x100000 /* WFSChildContext::max_file_size: 1 MiB */
#define WFS_CHILD_BLOCK_INFO_OFFSET 0xc0 /* WFSChildContext: where the block info records start */
#define WFS_BLOCK_INFO_SIZE      0x28   /* bytes of one block info record */
#define WFS_NUM_AIDS             0x10   /* entries of the per-aid tables of WFSChildContext */
#define WFS_MSG_OPEN_REQUEST     0      /* WFSiMessage::type, see arm9_a1fc0_file_share.h */
#define WFS_MSG_OPEN_REPLY       1
#define WFS_MSG_RELEASE_REQUEST  2
#define WFS_MSG_RELEASE_REPLY    3
#define LINK_UNUSED_BUFFER_SIZE  0x20  /* gLinkUnusedBuffer, allocated and never used */
#define LINK_MB_PARENT_MAX_SIZE  0x200 /* MB_ReadMultiBootParentBssDesc: parent_max_size... */
#define LINK_MB_CHILD_MAX_SIZE   0x20  /* ...child_max_size */
#define LINK_RECORD_SETTINGS     0x12   /* PlayerInputRecord::settings, byte offset */
#define LINK_RECORD_SIZE         0x24   /* sizeof(PlayerInputRecord) */
#define LINK_CM_STATE_STARTING   0 /* WM_Initialize accepted, waiting for its callback */
#define LINK_CM_STATE_MEASURING  1 /* measuring the allowed channels one by one */
#define LINK_CM_STATE_ENDING     2 /* WM_End accepted, waiting for its callback */
#define LINK_CM_STATE_IDLE       3 /* nothing running */
#define LINK_CM_ERR_INIT_FAILED  2 /* WM_Initialize's callback reported an error (reported as -2) */
#define LINK_CM_ERR_REFUSED      3 /* WM_MeasureChannel refused (reported as -3) */
#define LINK_CM_ERR_MEASURE      4 /* a measurement failed (reported as -4) */
#define LINK_CM_ERR_NO_CHANNEL   9 /* no allowed channel to measure (reported as -9) */
#define LINK_CM_ERR_BUSY         10 /* a measurement is already running (reported as -10) */
#define LINK_CM_BUSY_RATIO_START 0x65 /* past any real ccaBusyRatio (percent), so the first channel always wins */
#define LINK_CM_NEXT_NONE_LEFT   1  /* ChannelMeasure_MeasureNext: no allowed channel remains */
#define LINK_CM_NEXT_REFUSED     2  /* ...WM_MeasureChannel was refused */
#define LINK_PROFILE_EXCHANGE_STEPS 5 /* gProfileExchangeCountdown start (LINK_MAX_PLAYERS + 1); it drops by one per received packet */
#define LINK_RESYNC_FRAMES       3     /* gLinkResyncCountdown after a load signal or request */

#define WFS_ROM_ARCHIVE_NAME_LEN 3 /* the ROM archive's name, "rom" */
#define LINK_MEASURE_CCA_MODE    3    /* WM_MeasureChannel's ccaMode */
#define LINK_MEASURE_ED_THRESHOLD 0x11 /* its edThreshold */
#define LINK_MEASURE_TIME        0x1e /* ms to listen on each channel */
#define LINK_MAX_CHANNEL         14   /* the channels measured are 1 to this */
#define LINK_MB_PARENT_SIZE      0x1fe /* MB_SetParentCommParam: the parent packet size... */
#define LINK_MB_CHILD_SIZE       8     /* ...the child packet size... */
#define LINK_MB_MAX_CHILDREN     3     /* ...and the children a download-play parent serves */
#define LINK_MB_AIDS_MAX         15    /* the aids 1 to 15 MB_CommResponseRequest is tried with */
#define LINK_WM_SYSTEM_BUF_SIZE  0x1300 /* the WM_Initialize work buffer */
#define LINK_MB_WORK_SIZE        0xB000 /* MB_Init's work buffer */
#define LINK_MP_SEND_BUF_SIZE    0x220
#define LINK_MP_RECV_BUF_SIZE    0x480
/* gDownloadPlayParentStep, the steps of Link_StepDownloadPlayParent */
#define LINK_DLP_STEP_MEASURE_CHANNELS 0 /* allocate the MB work buffer and measure the channels */
#define LINK_DLP_STEP_WAIT_CHANNELS    1
#define LINK_DLP_STEP_START_PARENT     2 /* MB_Init and MB_StartParent on the chosen channel */
#define LINK_DLP_STEP_COLLECT_PROFILES 3 /* gather the connected children's profiles */
#define LINK_DLP_STEP_WAIT_ACCEPTED    4 /* every child must have been accepted */
#define LINK_DLP_STEP_REQUEST_BOOT     5 /* ask the children to boot (MB_COMM_RESPONSE_REQUEST_BOOT) */
#define LINK_DLP_STEP_SHUT_DOWN        6 /* MB_End */
#define LINK_DLP_STEP_WAIT_RELEASE     7

/* Link layout constants (WFS = the wireless file share, N16 names) */
#define LINK_MAX_PLAYERS         4  /* consoles in one link: one input record, MAC address and profile each */
#define LINK_MAC_SIZE            6  /* bytes of a MAC address */
#define LINK_PROFILE_SIZE        0x16 /* bytes of one player's profile, as posted in the send packet */
#define LINK_ALLOC_ALIGN         0x20 /* the WM, MB and sharing buffers are cache-line aligned */
/* Offsets in the packet the link sends (gLinkSendPacket) and receives */
#define LINK_PKT_FLAGS           0x0  /* the input record's flags, u16 */
#define LINK_PKT_PROFILE_INDEX   0x2  /* profile packets: which player's profile follows */
#define LINK_PKT_FRAME           0x2  /* input packets: the frame count */
#define LINK_PKT_PROFILE         0x3
#define LINK_PKT_KEYS            0x6
#define LINK_PKT_TOUCH_X         0x8
#define LINK_PKT_TOUCH_Y         0x9
#define LINK_PKT_TOUCH_DOWN      0xa
#define LINK_PKT_INPUT_YAW       0xb
#define LINK_PKT_PLAYER_COUNT    0xd  /* gLinkPostedPlayerCount */
#define LINK_PKT_LANGUAGE        0xe  /* gOwnerLanguage */
#define LINK_PKT_SETTINGS        0xf  /* the LINK_BYTE_* settings bytes */
#define LINK_SETTINGS_SIZE       0x11
/* WFS node states (WFSiFileList state) and the share's own (gWfsWork.state) */
#define WFS_NODE_FREE            0
#define WFS_NODE_LOADING         1
#define WFS_NODE_READY           2
#define WFS_NODE_RELEASING       3
#define WFS_STATE_READY          2
#define WFS_NUM_CACHE_PAGES      3
#define WFS_PAGE_SIZE            0x400 /* bytes of one cached file page */
#define WFS_ROM_ALIGN            0x20
#define WFS_ROM_ALIGN_MASK       (WFS_ROM_ALIGN - 1)
#define WFS_NUM_ROM_REGIONS      4 /* FAT, FNT, and the ARM9 and ARM7 overlay tables */
#define LINK_DATA_SHARING_PORT   0xc  /* the WM port of WM_StartDataSharing */
#define LINK_AID_BITMAP_ALL      0xf  /* the aid bits of all four consoles */
#define LINK_DATA_SHARING_LENGTH 0x20 /* bytes each console shares per frame */

/* NitroSDK's FS_IsBusy (fs_file.h). */
static inline int FS_IsBusy(const FSFile *p_file) {
    return (p_file->stat & FS_FILE_STATUS_BUSY) != 0;
}

/* The link module and the wireless layer under it: the input record each
   console samples every frame (gLocalInputRecord), the four players' copies of
   it (gPlayerInputRecords), the link's status and error bits (gLinkStatusFlags) and
   their accessors, the per-frame step for each link mode (Link_Step:
   local only, wireless, download-play parent), and below them the WM
   parent/child state machine, the measured-channel pick, data sharing, the
   WBT file share and the child's "rom" archive over it. No file name for it
   survives in the ROM: Link.cpp is coined.

   One translation unit, 121 functions:
   - Start: cstd::sqrt is its own unit with its own .init and .ctors, and
     Link_HasFileReadFailed is the first function after it.
   - End: SaveData2 is its own unit; its private magic gSaveMagic is used
     by its three functions and nothing else.
   - Data: the bss run from gLinkInitialized (the status words, the send
     packet gLinkSendPacket, the two input records, the parent parameters
     gLinkParentParamTemplate and the profiles gPlayerProfiles and
     gDownloadPlayProfiles) is used by the link half and the wireless half
     alike, their words interleaved.
   - Static init: sEmptyInit's empty constructor gives the file its .init
     (a bx lr) and .ctors word. Both sit directly after cstd::sqrt's, the
     unit before.
   - Order: mwccarm emits a file's functions in reverse source order, so
     the file runs from the highest address (OS_InitTick_Veneer) down.
     Link_StepWireless also carries ClearLinkErrors inlined, and only a
     function in the same file can be inlined.

   Everything here has C linkage; it is C++ for Memory::Allocate
   (Link_StepDownloadPlayParent, Link_AllocateOrFree, Link_AllocateBuffers) and the
   file-scope object. */

#define HW_SYSTEM_CLOCK 33514000

/* Link step timeouts, in frames (Link_StepWireless, Link_Init). */
#define LINK_STEP_TIMEOUT  300  /* a step once the link is up */
#define LINK_START_TIMEOUT 1200 /* the first step, a download-play child joining */
#define LINK_WAIT_TIMEOUT  600  /* Link_Init's handshake and load waits */

typedef struct {
    int start;
    int end;
} Entry;
/* WFS's ROM-table block: one leading word, then variable-length sections
 * whose first word is their uncompressed length. The FAT section comes first. */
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
    /* 0x494, just past the OSThread (0x94 bytes in this SDK). In this SDK a
       thread queue is a u16 bitmask, and OS_InitThreadQueue is a store of 0,
       which is the only use of it in src/ (WFSi_CreateTaskThread). */
    OSThreadQueue threadQueue;
} WFSiTask;
typedef struct {
    u32 kind : 4;
    u32 packetSizeHigh : 4; /* bits 8-11 of the packet size */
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
/* \x0a, not \n: without -nomapcr, mwccarm compiles \n to 0x0d, and the
   ROM has 0x0a. */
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

/* The WMParentParam Wireless_SetParentParameter hands to WM_SetParentParameter. */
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
u8 gDownloadPlayChildAccepted[4]; /* slot 0 is unused; uses start at gDownloadPlayChildAcceptedFromAid1 */
extern u8 gDownloadPlayChildAcceptedFromAid1[];
u16 gPlayerMacAddresses[4][3];
u16 gDownloadPlayMacAddresses[4][3];
extern u16 gDownloadPlayMacAddressesFromAid1[][3];
u16 gChannelMeasureCandidates[0xe];
MBGameRegistry gLinkGameRegistry;

/* gLinkSendPacket is the packet this console sends each frame, packed from
   the local record and unpacked the same way into gPlayerInputRecords below: +0x0
   flags, +0x2 frame, +0x6 keys, +0x8/+0x9/+0xa touch x/y/touch (one byte
   each), +0xb inputYaw, +0xd gLinkPostedPlayerCount, +0xe gOwnerLanguage, +0xf the
   0x11 bytes at the record's 0x12. While gProfileExchangeCountdown counts down it
   carries instead a chunk index at +0x2 and one of the 0x16-byte chunks at
   gPlayerProfiles at +0x3. */
u8 gLinkSendPacket[0x20] __attribute__((aligned(32)));

/* The WMParentParam template Link_Init keeps. */
WMParentParam gLinkParentParamTemplate;

/* A player's 0x16-byte profile as the link exchanges it (Link_StepWireless sends
   them a chunk at a time): the owner's favourite colour and nickname.
   gDownloadPlayProfiles and gPlayerProfiles are each a table of four (0x58 bytes,
   cleared by Link_Init); Link_GetPlayerProfile hands out player i's from
   gDownloadPlayProfiles in link mode 3 and from gPlayerProfiles otherwise. Off a
   download-play child Link_Init fills in entry 0 of both from the owner
   settings. Entries 1..3 of
   gDownloadPlayProfiles are the download-play children's, which Link_StepDownloadPlayParent
   fills in as they connect. */
MBUserInfo gPlayerProfiles[4];
MBUserInfo gDownloadPlayProfiles[4];
PlayerInputRecord gLocalInputRecord;
PlayerInputRecord gPlayerInputRecords[4];
char gWfsTaskBlock[0x498];

/* gWfsTaskThread is the OSThread constructed at +0x400 in this task block. */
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

/* OS_InitTick_Veneer -- tail-call veneer to OS_InitTick:
 * ldr ip, [pc]; bx ip; then the target's address.
 */

void OS_InitTick_Veneer(void) {
    OS_InitTick();
}

/* The OS tick count in milliseconds: ticks * 64 / (HW_SYSTEM_CLOCK / 1000).
 * A tick is 64 system-clock cycles (OSi_TICK_TIMERCONTROL runs timer 0 at
 * prescaler 64). pret's pokediamond spells the same expression in
 * Timer3CountToMilliSeconds. ShowCrashScreen hands the result to nds_printt
 * with the time template "99h59m59s999".
 * The quotient goes through _ll_udiv. */

u64 Tick_GetMilliseconds(void) {
    return OS_GetTick() * TICK_PRESCALER / (HW_SYSTEM_CLOCK / MILLIS_PER_SECOND);
}

/* The OS tick count in microseconds: ticks * 64 * 1000 / (HW_SYSTEM_CLOCK /
 * 1000). A tick is 64 system-clock cycles (OSi_TICK_TIMERCONTROL runs timer
 * 0 at prescaler 64), and HW_SYSTEM_CLOCK is the SDK's 33514000.
 * The quotient goes through _ll_udiv. */

u64 Tick_GetMicroseconds(void) {
    return OS_GetTick() * (TICK_PRESCALER * MILLIS_PER_SECOND) / (HW_SYSTEM_CLOCK / MILLIS_PER_SECOND);
}

/* WaitForVBlank_Veneer -- tail-call veneer to WaitForVBlank:
 * ldr ip, [pc]; bx ip; then the target's address.
 */

void WaitForVBlank_Veneer(void) {
    WaitForVBlank();
}

/* 1 if two 6-byte MAC addresses (three halfwords each) are equal, else 0.
   The parent's WM_StartParent callback (Wireless_OnStartParent) admits a child
   with it, and Link_StepWireless matches addresses with it. */
int MacAddress_Equals(unsigned short *a, unsigned short *b) {
    int i;
    for (i = 0; i < LINK_MAC_SIZE / 2; i++) {
        if (a[i] != b[i])
            return 0;
    }
    return 1;
}

/* 1 if a 6-byte MAC address (three halfwords) is all zero, else 0.
   Link_StepWireless skips the empty entries of its address table with it. */
int MacAddress_IsZero(unsigned short *o) {
    int i;
    for (i = 0; i < LINK_MAC_SIZE / 2; i++) {
        if (o[i] != 0)
            return 0;
    }
    return 1;
}

/* The read callback WFSi_ReplaceRomArchive gives the child's "rom" archive, a
   NitroSDK FS_ARCHIVE_READ_FUNC: the archive's tables are in memory, so a
   read copies size bytes from address pos to dst and succeeds (0). */

int WFSi_ReadRomCallback(FSArchive *p_arc, void *dst, u32 pos, u32 size) {
    MI_CpuCopy8((const void *)pos, dst, size);
    return 0;
}

/* The write callback WFSi_ReplaceRomArchive gives the child's "rom" archive, a
   NitroSDK FS_ARCHIVE_WRITE_FUNC: 1 (FS_RESULT_FAILURE) for every write. */

int WFSi_WriteRomCallback(FSArchive *p_arc, const void *src, u32 pos, u32 size) {
    return 1;
}

/* The child's archive proc. WFSi_ReplaceRomArchive installs it for every command with
 * FS_SetArchiveProc, and it returns NitroSDK FSResult codes.
 * A read (FS_COMMAND_READFILE, 0) fails with 5 (ERROR) until the share is
 * ready (state 2), and succeeds at once (0) when empty. Otherwise
 * WFSi_ReadRequest asks the parent for the data and the read goes asynchronous
 * (6, PROC_ASYNC). A write (1) is unsupported (4), and any other command
 * falls through to the default handling (8, PROC_UNKNOWN). */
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

/* Allocate one block for the card's FAT, FNT and both overlay tables (each
 * as its size word followed by the data rounded up to 0x20 bytes, after one
 * leading word) and store it as table / table_size. The parent fills it from
 * the ROM archive: it reads each region, then sets the leading word to the
 * larger of the block size and the largest FAT file. The child only
 * allocates. Its caller WFS_Init then registers the parent's block as
 * region 0x20000, or on the child passes table_size to WFSi_ReallocBitmap to grow
 * the receive work. */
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

    /* The leading word, then each region's size word and rounded data. */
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

/* Child: mount the file-share table block (WFSi_LoadTables's layout: a
 * leading word, then the FAT, FNT, ARM9 and ARM7 overlay tables, each as its
 * size word and data rounded up to 0x20) as the "rom" archive.
 * The calls have the NitroSDK FS shapes:
 * - FS_FindArchive finds the archive by name.
 * - FS_UnloadArchive unloads it.
 * - FS_SetArchiveProc installs WFSi_RomArchiveProc as its proc for every command.
 * - FS_LoadArchive loads it from the FAT and FNT here, at base 0.
 *   WFSi_ReadRomCallback copies from memory for reads, and WFSi_WriteRomCallback fails
 *   writes.
 * - FS_AttachOverlayTable attaches the two overlay tables.
 * Returns the block's leading word. */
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

/* The parent's loader thread: while the share is up (state), take each node
 * off the busy list; a loading one (state 1) has its region's file opened
 * from the ROM archive (FS_OpenFileDirect over
 * [rom_src, rom_src + rom_len), by own_id), its first three
 * 0x400-byte pages read into the cache, and is handed to WFSi_SendOpenAck; a
 * releasing one has its file closed and goes back to the free list
 * (WFSi_FromBusyToFree). The arc local is the archive FS_FindArchive finds (by name,
 * 3 characters). */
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

/* Start the file-share parent's loader thread (WFSi_TaskThread).
   OS_CreateThread takes (thread, entry, argument, stack top, stack size,
   priority 15 here), and OS_WakeupThreadDirect then wakes the thread. */
void WFSi_CreateTaskThread(void) {
    WFSiTask *blk = (WFSiTask *)gWfsTaskBlock;
    blk->threadQueue = 0;
    OS_CreateThread(&blk->thread, (void (*)(void *))WFSi_TaskThread, blk,
                    blk->stack + sizeof(blk->stack), sizeof(blk->stack), WFS_TASK_THREAD_PRIORITY);
    OS_WakeupThreadDirect(&blk->thread);
}

/* Stop the file-share loader thread (see WFSi_CreateTaskThread): until the thread is
 * terminated (state 2), wake it so that it sees state cleared and returns,
 * then join it (OS_JoinThread sleeps on its join queue). WFS_End calls
 * this at shutdown. */
void WFSi_EndTaskThread(void) {
    WFSiTask *blk = (WFSiTask *)gWfsTaskBlock;
    if (OS_IsThreadTerminated(&blk->thread))
        return;
    do {
        OS_WakeupThreadDirect(&blk->thread);
        OS_JoinThread(&blk->thread);
    } while (!OS_IsThreadTerminated(&blk->thread));
}

/* The parent's reply-send callback (WBT_PutUserData's; the WBTCommand it
 * is called with goes unread): once the file-sharing work is up (state) and
 * running as the parent, clear msg_busy, which WFSi_SendAck set after
 * its send, and let it send the next reply. */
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

/* A node has finished loading (WFSi_TaskThread). The children that asked for it
   while it was loading become owed a reply. If no child holds it yet, it is
   registered with WBT_RegisterBlock (with the first page as data when the region
   fits in 0x400 bytes) and moved to the ready list by WFSi_FromBusyToAlive. Each
   waiting child then takes a reference and gets the node's file id in its
   reply slot. Only while state is set. The third word is
   unused: WFSi_TaskThread passes 1 (reloaded from its frame into r2). */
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

/* Find the ready node whose file covers [offset, offset + size); 0 if none.
   WFSi_OnParentSystemCallback serves an open request from it. */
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

/* The parent's node for a child's request (offset, length): a loading node
 * already holding that extent, or a fresh one off the free list
 * (WFSi_FromFreeToBusy) with the extent stored and the loader thread woken
 * (WFSi_NotifyBusy). */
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

/* The parent's ready-list search: the first ready node (stat 2) whose
 * registered block is blockId (the WBT block id WBT_RegisterBlock stored in
 * info), else 0. */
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

/* Moves node off the list headed by *from onto the front of the list headed
 * by *to, with interrupts off. The parent's three node lists (free, ready,
 * busy) change only through here: WFSi_FromFreeToBusy, WFSi_FromBusyToAlive,
 * WFSi_FromAliveToBusy and WFSi_FromBusyToFree are its four moves.
 *
 * The search never advances: the loop either unlinks the node from behind
 * the head or breaks. A node third in its list is left where it is, and
 * nothing is moved. That is the ROM's code, not a
 * decompilation slip; with a pool of three nodes, a list can be three long. */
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

/* free -> busy: takes the free list's head to be loaded (state 1) and
 * counts it in busy_count. */
WFSiFileList *WFSi_FromFreeToBusy(WFSParentContext *area) {
    WFSiFileList *node;
    node = area->free_list;
    WFSi_MoveList(&area->free_list, &area->busy_list, node);
    node->stat = 1;
    area->busy_count += 1;
    return node;
}

/* busy -> ready: the loader has read the region's first pages and
 * WFSi_SendOpenAck has registered it (state 2). */
void WFSi_FromBusyToAlive(WFSParentContext *area, WFSiFileList *node) {
    WFSi_MoveList(&area->busy_list, &area->alive_list, node);
    node->stat = WFS_NODE_READY;
}

/* ready -> busy: no child reads the node's region any more, so the loader
 * closes its file (state 3, releasing). */
void WFSi_FromAliveToBusy(WFSParentContext *area, WFSiFileList *node) {
    WFSi_MoveList(&area->alive_list, &area->busy_list, node);
    node->stat = WFS_NODE_RELEASING;
}

/* busy -> free: the loader has closed the node's file (state 0), and the
 * node is no longer counted in busy_count. */
void WFSi_FromBusyToFree(WFSParentContext *area, WFSiFileList *node) {
    WFSi_MoveList(&area->busy_list, &area->free_list, node);
    node->stat = 0;
    area->busy_count -= 1;
}

/* The open request (kind 0) a child sends the parent: WFSiMessage's layout
 * (arm9_a1fc0_file_share.h), with the region's length and offset where the
 * replies carry flag and arg. WFSi_OnParentSystemCallback reads it back: it compares the two packet-size bytes with its own parent_packet_size,
 * and looks the region up by (offset, length) with WFSi_FindAlive and
 * WFSi_FindBusy. */

/* Child: ask the parent to open the region the FSFile read covers. The
 * receive work is grown to the read's length first, and the file is kept in
 * target_file until WFSi_OnChildSystemCallback completes it. */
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
    m.packetSizeHigh = (packetSize >> 8) & 0xff; // high byte of the packet size
    m.packetSizeLow = (u8)packetSize;
    WBT_PutUserData(1, &m, WBT_SIZE_USER_DATA, WFSi_OnSendMessageDone);
}

/* Send the pending file-sharing packet on port: WBT_MpParentSendHook (parent) or
 * WBT_MpChildSendHook (child), by is_parent, builds it in the buffer at +0x40 with
 * that side's packet size as the limit, then WM_SetMPDataToPort sends it to AIDs
 * 0xffff with WFSi_OnSetMPDataDone as the callback. */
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
    /* re-read through the symbol: `work->is_running` changes the .text bytes */
    work->send_idle = gWfsWork.is_running == 0;
}

/* The send callback WFSi_SetMPData hands the port send: unless the file
   share is shut down (state 0), raise send_idle, run WFSi_SendAck
   and send the next packet (WFSi_SetMPData). */
void WFSi_OnSetMPDataDone(void *arg) {
    WFSWork *g = &gWfsWork;
    if (g->state == 0)
        return;
    g->send_idle = 1;
    WFSi_SendAck();
    WFSi_SetMPData();
}

/* The file-sharing port receive callback. Once the work block is up
 * (state): CONNECTED lets the parent resend (WFSi_SetMPData) unless a
 * send is in flight; DISCONNECTED drops the child from the parent's
 * all_bitmap; PORT_RECV marks the sender connected and hands
 * its packet to the parent's handler (WBT_MpParentRecvHook), or on a child to
 * WBT_MpChildRecvHook. The argument is a NitroSDK WMPortRecvCallback
 * (private/wm_views.h). */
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
        gWfsStat = 0x80000000; // bit 31 set: the card-data IRQ was force-enabled above
    }

    OS_RestoreInterrupts(state);
}

/* WFSi_OnParentSystemCallback   [mwccarm 2004/b56]
 * Lever (notes 6y.1 refinement): the byte-triple store into gWfsRecvMsgTailBytes needs the
 * pooled base in r3 and the derived pointer (base + r6) in r2; every plain spelling
 * inverts them and stalls at 5 divergences. Three things must hold at once: the base
 * is a NAMED local, d9 is derived from that local rather than from the array symbol
 * again, and the zero-instruction self-select booster sits on the BASE (the shorter-
 * lived web), after the byte temps and immediately before the first store.
 * Boosting the DERIVED pointer is inert at all placements. Here the booster raises a
 * web toward the HIGHER-numbered scratch register, opposite to the callee-saved cases
 * in 6y. Do not drop `b9b = b9b ? b9b : b9b;` or fold b9b back to the array symbol.
 * Also improves 1.2/base|sp2|sp2p3 from 12 divergences to 7, so it is a better source
 * shape rather than a b56 accident. Link-verified: VERIFIED, 0 diffs, 0 blind.
 * Re-measured without the booster (b56, 0x46c unless noted): with volatile b9/ba
 * reads, 5 words (r2/r3 swapped); with plain reads, 7; the byte temps read before
 * d9 is formed, 8; d9 declared first, d9 taken as &b9b[r6], or d9 from the array
 * symbol, 7; three b9b[r6 + k] stores, 0x470; a 12-byte reply struct indexed off
 * gWfsWorkContext, 0x454. With the booster in place the volatile b9/ba reads and the
 * (Msg *)(int) casts on the word-0 and kind reads change nothing, so they are gone.
 */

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
                    *(int *)(base + r6 + 4) = p->own_id; // +4: the arg word of the aid's WFSiMessage slot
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
            /* the page read is no longer in flight */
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

/* Grow the child's receive work (WBT's packet bitmap) to cover a read of n
 * bytes, or with n < 0 reallocate it at the current max_file_size. */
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
        u32 payload = gWfsWork.parent_packet_size - 0xe;  /* bytes per packet */
        size = (child->max_file_size + payload - 1) / payload; /* packets */
    }
    size = ((size + 0x1f) >> 2) << 4; /* packets, then the work's size in bytes */
    work = WFSi_Alloc(size);
    child->recv_pkt_bmp_buf = work;
    child->recv_buf_packet_bmp_table[0] = child->recv_pkt_bmp_buf;
}

/* The FSFile a child read is for (WFSWork.target_file, set by
 * WFSi_ReadRequest). */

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

/* The other callees are C. */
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
                        node->own_id = (((int)node + 0xcc00cc0) - (int)saved) / FILE_SHARE_NODE_SIZE; // own_id = slot number + 0x1001 (0xcc00cc0 = 0x1001 slots of FILE_SHARE_NODE_SIZE)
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
                /* table_size is read through gWfsWork, not G, here and in the
                   child branch: the G-> spelling comes out 8 bytes short */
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
        /* WM_ReadStatus copies the WM status block into the child area's
           status (6 on a NULL buffer, then a cache-invalidated copy); its
           aid goes to WBT_SetOwnAid. */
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

/* The FSFile a child read is in flight on (target_file); only its archive is
 * read here. */

/* Shut the file share down: free the card tables (table), and as a child
 * cancel the read in flight and free the receive work (recv_pkt_bmp_buf). The
 * is_parent read goes through gWfsWork, not work, as WFSi_Free's
 * allocator reads do: the ROM reloads the block's address for it (through
 * work the function comes out shorter). */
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

/* The file share's state: 2 once it is ready.
   Link_Init waits for that before the download-play handshakes. */
int WFS_GetStatus(void) {
    return gWfsWork.state;
}

/* The parent's connected children, by AID bit (bit 0 is the parent). */
int WFS_GetCurrentBitmap(void) {
    return gWfsWork.context.parent.all_bitmap;
}

/* Set the children the parent answers as one group (sync_bitmap), leaving
   out bit 0, the parent itself, under the IRQ lock. Its one caller, Link_StepWireless, passes it WFS_GetCurrentBitmap's result
   when there are more than two players (gLinkPresentPlayerCount). */
void WFS_EnableSync(u32 val) {
    OSIntrMode saved = OS_DisableInterrupts();
    gWfsWork.context.parent.sync_bitmap = val & ~1u;
    OS_RestoreInterrupts(saved);
}

/* Allocate the link's buffers. On a download-play child, rebuild the parent's WMBssDesc into gParentBssDesc, keep its
   channel in gLinkChannel (and in gLinkParentParamTemplate's channel) and step its tgid. */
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
        MB_ReadMultiBootParentBssDesc(gParentBssDesc, LINK_MB_PARENT_MAX_SIZE, LINK_MB_CHILD_MAX_SIZE, 0, 1); // last two: the SDK ks_flag (0) and cs_flag (1)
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

/* Start the link as the parent (target mode 3), as Wireless_StartAsChild does
   for a child: from idle enable the hardware, while starting retarget,
   while running as child retarget and reset. Link_StepWireless starts it
   from idle when gLinkMode is 1. */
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

/* Start the link as a child (target mode 4): from idle, mark it starting
   (status 2) and enable the hardware (Wireless_Enable); while starting,
   just retarget; while running as parent, retarget and reset
   (Wireless_Reset), which reconnects as a child. Link_StepWireless starts it
   from idle when gLinkMode is 2. */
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

/* Shut the link down by its status gWirelessStatus: while starting (2),
   clear the target mode gWirelessTargetMode so the callback chain winds down;
   while running (3 or 4), clear it and reset (Wireless_Reset). Idle or
   error does nothing. Link_Init calls it when a handshake times out,
   Link_Step when the link mode drops to 0, and the card pull-out
   thread CardPulledOutThread until the status reads 0 or 1. */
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

/* The link status gWirelessStatus: 0 idle, 1 error, 2 starting, 3 running
   as parent, 4 running as child (Wireless_OnStartMP copies the target mode
   into it). */
int Wireless_GetStatus(void) {
    return gWirelessStatus;
}

/* This console's AID, gWirelessAid (0 for the parent); Wireless_OnStartConnect
   keeps it once connected and Wireless_OnReset clears it on a reset. */
int Wireless_GetAid(void) {
    return gWirelessAid;
}

/* Step the data sharing: WM_StepDataSharing sends sendData and receives into
   gDataSharingSet.
   On success store the received set's receivedBitmap in *out and return 1;
   else 0. */
int Wireless_StepDataSharing(unsigned char *sendData, unsigned short *out) {
    if (WM_StepDataSharing(gDataSharingInfo, sendData, gDataSharingSet) != WM_ERRCODE_SUCCESS)
        return 0;
    *out = gDataSharingSet->receivedBitmap;
    return 1;
}

/* daPly_c aid's packet in the last shared-data step: WM_GetSharedDataAddress
   on the sharing info gDataSharingInfo and received set gDataSharingSet.
   Link_StepWireless unpacks each player's packet through it. */
void *Wireless_GetSharedData(unsigned short aid) {
    return WM_GetSharedDataAddress(gDataSharingInfo, gDataSharingSet, aid);
}

/* Reload the parent parameters from the template at gLinkParentParamTemplate
 * and give the session the next tgid. */
void Wireless_ReloadParentParam(void) {
    MI_CpuCopy32(&gLinkParentParamTemplate, gWirelessParentParam, sizeof(WMParentParam));
    gParentTgid = gParentTgid + 1;
    gWirelessParentParam->tgid = gParentTgid;
}

/* Empty: the callback Wireless_SetEntry hands its open/close-entry request. */
void Wireless_OnSetEntry(void *arg) {}

/* The callback Wireless_Enable hands WM_Enable. On success, for target mode gWirelessTargetMode 0 disable the
   hardware again (Wireless_Disable); for 3 or 4 power it on (Wireless_PowerOn).
   An error sets the link status gWirelessStatus to 1. */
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

/* The callback Wireless_Disable hands WM_Disable. On success the link status gWirelessStatus drops to 0 (idle),
   and a pending target mode gWirelessTargetMode starts the link again: 3 as
   parent (Wireless_StartAsParent), 4 as child (Wireless_StartAsChild). An error sets the
   status to 1. */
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

/* The callback Wireless_PowerOn hands WM_PowerOn. On success, for target mode gWirelessTargetMode 0 power off again
   (Wireless_PowerOff). For 3 (parent), install the indication callback
   (Wireless_SetIndicationCallback), then set the parent up (Wireless_ReloadParentParam,
   Wireless_SetParentParameter); for 4 (child), install it and connect
   (Wireless_StartConnect). A refused request clears the mode and resets
   (Wireless_Reset). An error sets the link status gWirelessStatus to 1. */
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

/* The callback Wireless_PowerOff hands WM_PowerOff. On success, for target mode gWirelessTargetMode 0 disable the
   hardware (Wireless_Disable); for 3 or 4 power it on again (Wireless_PowerOn).
   An error sets the link status gWirelessStatus to 1. */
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

/* Empty: the WM indication callback Wireless_SetIndicationCallback installs. */
void Wireless_OnIndication(void *arg) {}

/* A file-scope object with an empty inline constructor. mwcc emits the
   4-byte bx lr. The object stays static so the linker drops
   it: the cartridge has no storage for it, since this file's .bss run
   starts, right after cstd_sqrt's. */
static EmptyInit sEmptyInit;

/* The callback Wireless_Reset hands WM_Reset (command 1).
   On success clear the AID gWirelessAid and go on by target mode
   gWirelessTargetMode: 0 powers off (Wireless_PowerOff); 3 sets the parent up
   again (Wireless_ReloadParentParam, then Wireless_SetParentParameter); 4 connects to the parent
   again (Wireless_StartConnect). A refused request clears the mode and resets.
   An error sets the link status gWirelessStatus to 1. */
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

/* The callback Wireless_SetParentParameter hands WM_SetParentParameter. On success, for target mode gWirelessTargetMode 3 (parent) start
   the parent (Wireless_StartParent); if that is refused, clear the mode and
   reset (Wireless_Reset). For 0 and 4 (child) just reset. An error
   clears the mode and resets. */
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

/* The parent's WM_StartParent callback. A connecting child stays only when
 * its MAC address equals one of the three entries of gDownloadPlayMacAddressesFromAid1 whose
 * gDownloadPlayChildAcceptedFromAid1 flag is set (MacAddress_Equals compares the three halfwords);
 * gPlayerMacAddresses[aid] then takes the address. Any other child is
 * disconnected (WM_Disconnect). */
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
                item_p += 3; // a MAC address is three u16
            } while (cnt < LINK_MAX_PLAYERS);

            /* matched kept: an int-returning inline search predicate re-colours the loop */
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

/* The callback Wireless_StartConnect hands WM_StartConnect. An
   error clears gWirelessTargetMode and resets the link (Wireless_Reset). On
   success it resets when gWirelessTargetMode is 0 or 3, returns when it is
   anything but 4, and at 4 follows the state:
     CONNECTED: keep the AID in gWirelessAid (Wireless_GetAid returns
       it); unless gWirelessStatus is 4, start MP (Wireless_StartMP returns 1
       when WM_StartMP is accepted) and clear gWirelessTargetMode and reset if not.
     DISCONNECTED: clear gWirelessTargetMode; reset unless gWirelessStatus is 2.
     CONNECT_START, BEACON_LOST: nothing.
     anything else: clear gWirelessTargetMode and reset. */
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

/* The WM_StartMP callback Wireless_StartMP installs. On MP_START: in link
   mode 0 reset; as parent (3) or child (4) start data sharing
   (Wireless_StartDataSharing), and if that fails clear the mode and reset, else copy
   the mode into the link status gWirelessStatus and go on (WFS_Start).
   TIMEOUT, INVALID_POLLBITMAP and SEND_FAILED are let pass; any other
   error clears the mode and resets. */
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

/* Open (gWirelessEntryOpen 1) or close (0) the parent to new children:
   WMi_SetMPParentFlag sends WM command 0x23 with that flag, MP-parent state only,
   and Wireless_OnSetEntry (empty) as the callback. Link_StepWireless closes it when
   every child slot is taken and reopens it when one frees, which is what
   the SDK's WM_SetEntry does. As Wireless_PowerOff otherwise. */
int Wireless_SetEntry(void) {
    if (WMi_SetMPParentFlag(Wireless_OnSetEntry, gWirelessEntryOpen) != WM_ERRCODE_OPERATING) {
        gWirelessStatus = WIRELESS_ERROR;
        return 0;
    }
    return 1;
}

/* Enable the wireless hardware: WM_Enable sends WM command 3 (the
   SDK's WM_APIID_ENABLE, ready state only) with Wireless_OnEnable as the
   callback. As Wireless_PowerOff otherwise. */
int Wireless_Enable(void) {
    if (WM_Enable(Wireless_OnEnable) != WM_ERRCODE_OPERATING) {
        gWirelessStatus = WIRELESS_ERROR;
        return 0;
    }
    return 1;
}

/* Disable the wireless hardware: WM_Disable sends WM command 4 (the
   SDK's WM_APIID_DISABLE, stop state only) with Wireless_OnDisable as the
   callback. As Wireless_PowerOff otherwise. */
int Wireless_Disable(void) {
    if (WM_Disable(Wireless_OnDisable) != WM_ERRCODE_OPERATING) {
        gWirelessStatus = WIRELESS_ERROR;
        return 0;
    }
    return 1;
}

/* Power the wireless hardware on: WM_PowerOn sends WM command 5 (the
   SDK's WM_APIID_POWER_ON, stop state only) with Wireless_OnPowerOn as the
   callback. As Wireless_PowerOff otherwise. */
int Wireless_PowerOn(void) {
    if (WM_PowerOn(Wireless_OnPowerOn) != WM_ERRCODE_OPERATING) {
        gWirelessStatus = WIRELESS_ERROR;
        return 0;
    }
    return 1;
}

/* Power the wireless hardware off: WM_PowerOff sends WM command 6 (the
   SDK's WM_APIID_POWER_OFF, idle state only) with Wireless_OnPowerOff as the
   callback. A refusal sets the link status gWirelessStatus to 1 (error) and
   returns 0; otherwise 1. Wireless_PowerOn, Wireless_Disable, Wireless_Enable
   and Wireless_SetEntry are the same wrapper on other commands.
   Wireless_Reset is close: it sends WM command 1 (WM_Reset)
   but shuts the file share down (WFS_End) before it checks the
   result. */
int Wireless_PowerOff(void) {
    if (WM_PowerOff(Wireless_OnPowerOff) != WM_ERRCODE_OPERATING) {
        gWirelessStatus = WIRELESS_ERROR;
        return 0;
    }
    return 1;
}

/* Install Wireless_OnIndication as the WM indication callback. A refusal sets the link status gWirelessStatus to 1
   (error). */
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

/* Set the parent parameters: WM_SetParentParameter on the
   WMParentParam in gWirelessParentParam, with Wireless_OnSetParentParameter as the callback, which
   starts the parent (Wireless_StartParent). 1 when the request is accepted (2). */
int Wireless_SetParentParameter(void) {
    return WM_SetParentParameter(Wireless_OnSetParentParameter, gWirelessParentParam) == WM_ERRCODE_OPERATING;
}

/* Start as parent: WM_StartParent sends WM command 8 (the SDK's
   WM_APIID_START_PARENT) with Wireless_OnStartParent as the callback. 1 when the
   request is accepted (2). */
int Wireless_StartParent(void) {
    return WM_StartParent(Wireless_OnStartParent) == WM_ERRCODE_OPERATING;
}

/* Connect to the chosen parent: WM_StartConnect on the
   WMBssDesc in gParentBssDesc, no SSID, with Wireless_OnStartConnect as the callback.
   1 when the request is accepted (2). */
int Wireless_StartConnect(void) {
    return WM_StartConnect(Wireless_OnStartConnect, gParentBssDesc, 0) == WM_ERRCODE_OPERATING;
}

/* Wireless_StartMP
 * Compiler mwccarm 1.2/sp2p3, flags:
 * -O4,p -enum int -lang c99 -char signed -interworking -proc arm946e -gccext,on -msgstyle gcc
 * The ne-path must be textually first: plain ==/!= return spellings canonicalize to
 * moveq-first (see notes/mwccarm-codegen.md); return r == 2, ?1:0, if/else and a
 * switch were re-tried and differ, so the r == 2 arm is left empty. */

/* WM_StartMPEx's mpFreq (the sixth argument) is 1 unless the parent
 * parameters ask for continuous MP (CS_Flag). */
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

/* Start data sharing once MP is running: WM_StartDataSharing
   on the 0x420-byte WMDataSharingInfo Link_AllocateBuffers allocates
   into gDataSharingInfo, port 0xc, the four AIDs 0..3 (0xf), 0x20 bytes per
   station, and double mode when gLinkBufferMode (Link_AllocateBuffers's argument) is
   at most 1. 1 when it succeeds, 0 when it fails. */
int Wireless_StartDataSharing(void) {
    int flag = (gLinkBufferMode <= 1) ? 1 : 0;
    if (WM_StartDataSharing(gDataSharingInfo, LINK_DATA_SHARING_PORT, LINK_AID_BITMAP_ALL, LINK_DATA_SHARING_LENGTH, flag) != WM_ERRCODE_SUCCESS)
        return 0;
    return 1;
}

/* Pick a quiet wireless channel. sysBuf is the WM system buffer
   (Link_StepDownloadPlayParent allocates 0xb000 bytes), callback the one that receives
   the {result, channel} pair (Link_OnChannelMeasured). Refuse with -10 unless idle
   (state 3); then initialize WM (WM_Initialize, command 0, DMA 1) with
   ChannelMeasure_WmCallback as the callback: -1 if that is refused, else state 0.
   Every allowed channel is then measured and one of the least busy drawn
   at random (OnChannelMeasured), the shape of NitroSDK's wireless sample
   library's channel measurement. */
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

/* The WM callback for the channel measurement, by the API id of the
   result: WM_Initialize fails with -2 or starts measuring,
   WM_MeasureChannel goes to OnChannelMeasured, and WM_End returns to idle,
   reports gChannelMeasureOutcome and drops the caller's callback. Anything else
   just reports. */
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

/* Begin measuring once WM has initialized: clear the outcome, seed the
   best busy ratio above any real one (0x65, past 100 percent) and measure
   from channel 1. No allowed channel ends with -9, a refused request with
   -3; otherwise enter state 1. */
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

/* Measure the next channel from `channel` on that the allowed-channel mask
   (WM_GetAllowedChannel, read from the WM status) permits: 1 when none is left
   up to channel 14, 2 when the measure request (WM_MeasureChannel: WM command
   0x1e, the SDK's WM_APIID_MEASURE_CHANNEL, with ccaMode 3, edThreshold
   0x11 and a measure time of 0x1e) is refused, else 0. */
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

/* One channel measured: end with -4 if it failed. Otherwise keep the least
   busy ratio in gChannelMeasureBestRatio and the channels that share it in
   gChannelMeasureCandidates (gChannelMeasureCandidateCount of them), then measure the next allowed
   channel. Once none is left, draw one of the kept channels with
   OS_GetTickLo and finish with it; a refused request finishes with -3. */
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

/* Finish a measurement with outcome v (a channel, or a negative error):
   keep it in gChannelMeasureOutcome for the WM_End callback to report, start
   WM_End and enter state 2. */
void ChannelMeasure_Finish(short v) {
    gChannelMeasureOutcome = v;
    ChannelMeasure_EndWm();
    ChannelMeasure_SetState(LINK_CM_STATE_ENDING);
}

/* Shut the wireless hardware down after a measurement: WM_End
   sends WM_APIID_END (2) through callback slot 2, with
   ChannelMeasure_WmCallback as the callback, and anything but 2 (the SDK's
   WM_ERRCODE_OPERATING, "accepted") halts. */
void ChannelMeasure_EndWm(void) {
    if (WM_End(ChannelMeasure_WmCallback) == WM_ERRCODE_OPERATING)
        return;
    OS_Terminate();
}

/* Set the channel measurement's state word. As the callers use it: 0
   initializing WM (ChannelMeasure_Start), 1 measuring (ChannelMeasure_Begin), 2 shutting
   WM down (ChannelMeasure_Finish), 3 idle, set when WM_End completes
   (ChannelMeasure_WmCallback). ChannelMeasure_Start refuses to start unless it reads 3. */
void ChannelMeasure_SetState(int v) {
    gChannelMeasureState = v;
}

/* Report the channel measurement's outcome to the caller's callback
   (gChannelMeasureCallback, set by ChannelMeasure_Start): a positive x is the chosen channel,
   sent with result 0; zero or a negative error code is sent as the result
   with channel 0. */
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

/* Link_OnWfsStateChanged -- the WFS state callback: a tail-call veneer to
 * WFS_GetStatus (ldr ip, [pc]; bx ip; then the target's address). The
 * state argument is unused.
 */

void Link_OnWfsStateChanged(int state) {
    WFS_GetStatus();
}

/* The allocator callback the link hands its users: allocate `size` bytes
 * (32-byte aligned) when ptr is 0, else free ptr and return 0. The first
 * argument is unused. */

void *Link_AllocateOrFree(void *arg, unsigned int size, void *ptr) {
    if (ptr == 0)
        return Memory::Allocate(size, LINK_ALLOC_ALIGN);
    Memory::Deallocate(ptr);
    return 0;
}

/* The link step for modes 1 and 2 (Link_Step): pack the local input
   record into the send packet (see gLinkSendPacket), hand it to the link, and
   unpack each player's received packet (Wireless_GetSharedData, by player index) into
   gPlayerInputRecords. The loop runs until the link reports the frame synced or
   the timeout (0x12C frames, 0x4B0 the first time) runs out. */
void Link_StepWireless(void) {
    /* Declared in the ROM's register-assignment order: grouping these by
       use moves 42 words. */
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

    /* allReady, allIn, anyIn and allEnd stay 0/1 search flags: an inline
       AllPeersHave()/AnyPeerHas() predicate re-colours registers (13-17 insns).
       Their loops walk a PlayerInputRecord pointer beside the index; indexing
       gPlayerInputRecords[i] directly changes the loop's codegen. */
    if (gLinkNeedsBuffers != 0) {
        Link_AllocateBuffers(2); // gLinkBufferMode 2: the buffers of a child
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
                            case 2: // the third player's profile
                                MI_CpuClear8(&gPlayerProfiles[2], LINK_PROFILE_SIZE);
                                MI_CpuCopy8(hostPkt + LINK_PKT_PROFILE, &gPlayerProfiles[2], LINK_PROFILE_SIZE);
                                break;
                            case 3: // the fourth player's profile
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
                                        if (gLinkPresentPlayerCount > 2) { // WFS_EnableSync is only needed once more than two consoles share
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
                    /* LINK_BYTE_SYNC_WINGS is LINK_BYTE_SYNC_POSITION on the cartridge
                       (LinkSettings.h), so this never fires. */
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

/* The parent state callback Link_StepDownloadPlayParent installs
   (MB_CommSetParentStateCallback). When child aid (0..3) connects it keeps
   the child's MAC address in that slot of gDownloadPlayMacAddresses; on
   MB_COMM_PSTATE_END it raises gDownloadPlayWaitReleased, which Link_StepDownloadPlayParent waits on.
   The other states are ignored. */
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

/* The callback Link_StepDownloadPlayParent hands ChannelMeasure_Start: on success, keep the
   channel in gLinkChannel (as Link_AllocateBuffers sets it from the parent's
   WMBssDesc) and raise gChannelMeasureDone. */
void Link_OnChannelMeasured(ChannelMeasureReply *reply) {
    if (reply->result != 0)
        return;
    gLinkChannel = reply->channel;
    gChannelMeasureDone = 1;
}

/* Link mode 3's step (Link_Step), a download-play parent by its
   shape. Step 0 allocates 0xb000 bytes of work and picks a channel
   (ChannelMeasure_Start, with Link_OnChannelMeasured keeping it). Step 2 starts the
   parent with ids from gLinkParentParamTemplate (the block Link_Init keeps),
   this console's profile and Link_OnParentStateChanged as the state callback. Step 3
   seats up to three children: a child in state 0xa is answered with 1,
   one past the third with 0, and once gDownloadPlayWaitReleased is up and all are
   counted every child is answered with 2. Step 4 waits until each seated
   child is ready (MB_CommIsBootable), step 5 answers them with 3, and step 6
   ends it. A stop request (gDownloadPlayStopRequest) in step 3, or a child lost in
   steps 4 and 5, jumps to step 6; a lost child also sets link error bit
   4. Every frame the local input record gLocalInputRecord is copied into all
   four records of gPlayerInputRecords, and the channel goes into bits 8-11 of
   gLinkStatusFlags. */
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

        gLinkStatusFlags |= 0x9000; // LINK_STATUS_SHARING | 0x1000 (that bit has no name)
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
        gLinkStatusFlags &= 0x6FFF; // clears LINK_STATUS_SHARING and 0x1000 (see the set above)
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

    /* The same copy as Link_StepLocal, without clearing 0x8000. Here the
       settings bytes go through two walking byte pointers: an
       indexed settings[i] loop colours the registers differently. */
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
            dst[LINK_RECORD_SETTINGS] = dst[LINK_RECORD_SETTINGS + LINK_RECORD_SIZE] = dst[LINK_RECORD_SETTINGS + 2 * LINK_RECORD_SIZE] = dst[LINK_RECORD_SETTINGS + 3 * LINK_RECORD_SIZE] = src[LINK_RECORD_SETTINGS]; // the settings byte in the records of players 1 to 3
            src++;
            dst++;
        }
    }
}

/* The local-only link step (Link_Step, mode 0): clear the record's 0x8000
   flag and copy this frame's input record (gLocalInputRecord) into all four
   player records of gPlayerInputRecords. Each field is copied with one chained
   assignment, record 3 first: the cartridge reads every record back before
   it stores the next, which is how mwccarm evaluates a = b = c, and takes
   the touch samples of records 3, 2 and 1 from their own addresses (three
   literal-pool words, one per record). The byte loop runs 0x11
   times, over every settings byte. */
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

/* Sample this frame's local input into gLocalInputRecord, the buttons and the
   calibrated touch point, then run the link step for the current mode
   (gLinkMode: 0 local only, Link_StepLocal; 1 and 2 Link_StepWireless; 3
   Link_StepDownloadPlayParent) and count the frame. When the mode has just dropped back to
   0 from 1 or 2, it shuts the link down with Wireless_Shutdown. */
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

/* The owner settings OS_GetOwnerInfo copies out of the firmware's user info at
   0x27ffc80: NitroSDK's OSOwnerInfo, which OS_GetOwnerInfo fills in (the
   language there is the one StartLink switches on). This is the older
   SDK's 0x50-byte layout: nickName and comment have no terminator slot. */
typedef struct {
    u8 language;        /* 0x00 */
    u8 favoriteColor;   /* 0x01 */
    u8 birthday[2];     /* 0x02 -- month, day */
    u16 nickName[10];   /* 0x04 */
    u16 nickNameLength; /* 0x18 */
    u16 comment[26];    /* 0x1a */
    u16 commentLength;  /* 0x4e */
} OwnerInfo;

/* Start the link (StartLink passes per-language data): keep the 0x40 and
   0x1c bytes it is given, clear the input records, profiles and link state.
   A download-play child (MB_IsMultiBootChild) takes mode 2 and runs the
   link step (Link_Step) until each of four handshake waits is met, 0x4b0
   frames for the first and 0x258 for the rest; a wait that runs out flags
   gLinkStatusFlags bit 0, shuts the link down and parks the thread. Otherwise
   this console fills in its own profile from the owner settings. */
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

/* Settings byte `byte` of link player `player` (gPlayerInputRecords[player].
   settings; a link player is one console, 0 the parent). SetLinkByte writes the same bytes in
   this console's own record, gLocalInputRecord. LinkSettings.h maps the bytes
   and declares the accessors that give the bits their roles (ready, warp,
   go, course, session mask, controller mode). */
unsigned char GetLinkByte(int player, int byte) {
    return gPlayerInputRecords[player].settings[byte];
}

/* Set link settings byte `byte` in this console's own input record
   gLocalInputRecord: the writer the LinkSettings.h accessors pair with
   GetLinkByte. */
void SetLinkByte(int byte, int value) {
    gLocalInputRecord.settings[byte] = value;
}

/* Player i's camera input yaw, as Link_SetPlayerInputYaw stored it. The field is
   unsigned (both record copies read it back with ldrh); returning it as a
   short is what gives this read its ldrsh. */
short GetAngleToCamera(int i) {
    return gPlayerInputRecords[i].inputYaw;
}

/* Set player idx's input yaw (GetAngleToCamera reads it back). */
void Link_SetPlayerInputYaw(int idx, unsigned short val) {
    gPlayerInputRecords[idx].inputYaw = val;
}

/* Store the camera's input yaw in the input record (gLocalInputRecord.inputYaw);
   dCamera_c::Behavior passes mAngle.y + mInputYawLag. */
void Link_SetLocalInputYaw(int v) {
    gLocalInputRecord.inputYaw = v;
}

/* daPly_c idx's held buttons (UpdatePadData and the DSMT scene read them). */
unsigned short Link_GetPlayerKeys(int idx) {
    return gPlayerInputRecords[idx].keys;
}

/* The input record's frame counter (gLocalInputRecord.frame, counted up by
   Link_Step). The VS stage seeds from it. */
u32 Link_GetFrameCounter(void) {
    return gLocalInputRecord.frame;
}

/* daPly_c idx's touch sample (x, y, touch, validity at +0x4); UpdateTouchInfo
   and the DSMT scene read it. */
TPData *Link_GetPlayerTouch(int idx) {
    return &gPlayerInputRecords[idx].touch;
}

/* How many players are present: Link_StepWireless counts the records whose
   flag 0x8000 is set; it is 1 for local play (Link_Step) and while
   Link_Init starts the link. */
int Link_GetPresentPlayerCount(void) {
    return gLinkPresentPlayerCount;
}

/* This console's player index on the link, gLinkLocalPlayerId (0 for the
   parent): the AID Link_StepWireless takes from Wireless_GetAid. dScStage_c::
   InitResources keeps it as gLocalPlayerId; the LinkSettings.h setters
   read this player's byte back before rewriting it. */
int GetLocalPlayerId(void) {
    return gLinkLocalPlayerId;
}

/* The link status bits of gLinkStatusFlags that mask selects.
   Session_Update and RunMainLoop test the error bits 0x9d with it, and
   Watchdog_AlarmHandler the busy bit 0x2000, held while a link step waits for the
   other consoles. */
unsigned short GetLinkStatus(unsigned short mask) {
    return gLinkStatusFlags & mask;
}

/* Clear the link error bits 0x9f of gLinkStatusFlags and the two sync bytes of
   the local input record gLocalInputRecord (one byte on the cartridge, cleared
   twice: see LINK_BYTE_SYNC_WINGS). Session_Start calls it when a session starts,
   and dMeter_c when it sets up. Link_StepWireless runs the same three statements
   inline in its error countdown, so the two shared a translation unit. */
void ClearLinkErrors(void) {
    gLinkStatusFlags &= (u16)~(LINK_STATUS_ERRORS | LINK_STATUS_FRAME_MISMATCH);
    gLocalInputRecord.settings[LINK_BYTE_SYNC_POSITION] = 0;
    gLocalInputRecord.settings[LINK_BYTE_SYNC_WINGS] = 0;
}

/* The link mode gLinkMode that Link_SetMode sets (0 local only, 1 and 2
   Link_StepWireless, 3 Link_StepDownloadPlayParent). */
int Link_GetMode(void) {
    return gLinkMode;
}

/* Set the link mode gLinkMode (Link_Step runs the link step for it:
   0 local only, 1 and 2 Link_StepWireless, 3 Link_StepDownloadPlayParent). */
void Link_SetMode(int v) {
    gLinkMode = v;
}

/* While link bit 0x8000 of gLinkStatusFlags is set (Link_StepDownloadPlayParent sets it
   with 0x1000), WM_GetLinkLevel's value, else 0. Session_DrawLinkIcon indexes its
   link icon table gLinkIconOamTable with it. */
int Link_GetSignalLevel(void) {
    if ((gLinkStatusFlags & LINK_STATUS_SHARING) == 0)
        return 0;
    return WM_GetLinkLevel();
}

/* Nonzero only on the host: not a download-play child
   (MB_IsMultiBootChild) and player 0. The inverse of Link_IsNotHost. */
int Link_IsHost(void) {
    if (MB_IsMultiBootChild())
        return 0;
    return gLinkLocalPlayerId == 0;
}

/* gLinkLocalPlayerId is this console's player index on the link: the AID that
   Link_StepWireless takes from Wireless_GetAid, 0 for the parent. */

/* Nonzero unless this console is the host: a download-play child
   (MB_IsMultiBootChild) or any player but 0.
   Link_IsHost is the same test the other way round. */
int Link_IsNotHost(void) {
    if (MB_IsMultiBootChild())
        return 1;
    return gLinkLocalPlayerId != 0;
}

/* Whether player i's record has flag 0x8000 (Link_Step sets it in each
 * frame's local record, gLocalInputRecord). */
int Link_IsPlayerPresent(int i) {
    return (gPlayerInputRecords[i].flags & INPUT_RECORD_PRESENT) != 0;
}

/* Drop the load request, flag 0x4000 of this console's input record
   (Link_RaiseLoadRequest), once the course resources are in (dScEntry_c, dScMB_c). */
void Link_DropLoadRequest(void) {
    gLocalInputRecord.flags &= (u16)~INPUT_RECORD_LOAD_REQUEST;
}

/* Raise flag 0x4000 of this console's input record, the load request:
   once every present child has it, player 0 sets 0x2000 in its own record
   (Link_StepWireless), which Link_IsLoadSignalRaised reads. dScEntry_c::EnterMatchLoading
   and Link_Init raise it; Link_DropLoadRequest drops it. */
void Link_RaiseLoadRequest(void) {
    gLocalInputRecord.flags |= INPUT_RECORD_LOAD_REQUEST;
}

/* Flag 0x2000 of player 0's input record (gPlayerInputRecords[0].flags): the load
   signal player 0 raises once every present child has posted its load
   request (Link_RaiseLoadRequest), and drops when none has. */
int Link_IsLoadSignalRaised(void) {
    return (gPlayerInputRecords[0].flags & INPUT_RECORD_LOAD_SIGNAL) != 0;
}

/* Raise gDownloadPlayWaitReleased, the flag the mode-3 link step (Link_StepDownloadPlayParent)
   waits on in steps 3 and 7; Link_OnParentStateChanged raises it on parent state 12.
   dScEntry_c reaches it through the veneer Link_ReleaseDownloadPlayWait_Veneer. */
void Link_ReleaseDownloadPlayWait(void) {
    gDownloadPlayWaitReleased = 1;
}

/* Raise gDownloadPlayStopRequest, which tells the mode-3 link step (Link_StepDownloadPlayParent)
   to wind down. Session_Stop calls it. */
void Link_RequestDownloadPlayStop(void) {
    gDownloadPlayStopRequest = 1;
}

/* daPly_c idx's 0x16-byte profile: from gDownloadPlayProfiles in link mode 3,
   else from gPlayerProfiles (four entries each; see Link_Init). */
MBUserInfo *Link_GetPlayerProfile(int idx) {
    if (gLinkMode == LINK_MODE_DOWNLOAD_PLAY_PARENT)
        return &gDownloadPlayProfiles[idx];
    return &gPlayerProfiles[idx];
}

/* gLinkPostedPlayerCount, the player count the parent posts: a child copies it from
   byte 0xd of the parent's packet (Link_StepWireless), and Link_Init waits
   until the counted players (Link_GetPresentPlayerCount) reach it. */
int Link_GetPostedPlayerCount(void) {
    return gLinkPostedPlayerCount;
}

int GetOwnerLanguage(void) {
    return gOwnerLanguage;
}

/* Raise the link handshake flag, 0x1000 of this console's input record
   (Session_ArmHandshake; Link_PollHandshake polls it). */
void Link_RaiseHandshakeFlag(void) {
    gLocalInputRecord.flags |= INPUT_RECORD_HANDSHAKE;
}

/* Clear the link handshake's passed latch (Session_ArmHandshake). */
void Link_ClearHandshakeLatch(void) {
    gLinkHandshakePassed = 0;
}

/* The link handshake's poll (Session_IsHandshakeDone): keep flag 0x1000 raised in this
   console's input record (gLocalInputRecord.flags) and return 1, clearing the
   latch, once Link_StepWireless has set gLinkHandshakePassed -- which it does when every
   present player's record carries 0x1000. */
int Link_PollHandshake(void) {
    gLocalInputRecord.flags |= INPUT_RECORD_HANDSHAKE;
    if (gLinkHandshakePassed != 0) {
        gLinkHandshakePassed = 0;
        return 1;
    }
    return 0;
}

/* Check a file operation's result: nonzero passes (1). Zero sets link
   error bit 0x80 in gLinkStatusFlags and returns whether this is a
   download-play child (MB_IsMultiBootChild), which cannot read the
   card again; myFS_ReportFailure then sleeps the thread (see myFS_ReadFile.c). */
int Link_CheckFileResult(int arg) {
    if (arg != 0)
        return 1;
    gLinkStatusFlags |= LINK_STATUS_FILE_READ_FAILED;
    return MB_IsMultiBootChild() != 0;
}

/* Whether a file read has failed (link error bit 0x80 of gLinkStatusFlags,
   set by Link_CheckFileResult). LoadOverlay, UnloadOverlay and UnloadOverlayIfLoaded
   then leave the overlay's RAM alone, and dScMb_c waits on it. */
int Link_HasFileReadFailed(void) {
    return (gLinkStatusFlags & LINK_STATUS_FILE_READ_FAILED) != 0;
}

} /* extern "C" */
