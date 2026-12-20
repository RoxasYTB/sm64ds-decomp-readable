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

static inline int FS_IsBusy(const FSFile* p_file)
{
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
} wfs_table_section;
typedef struct {
    u32 largest_file_size;
    wfs_table_section fat;
} wfs_table_block;
struct Pair {
    int* data;
    int size;
};
typedef struct {
    char stack[0x400];
    OSThread thread;

    OSThreadQueue thread_queue;
} wf_si_task;
typedef struct {
    u32 kind : 4;
    u32 packet_size_high : 4;
    u32 length : 24;
    u32 offset;
    u8 packet_size_low;
} open_request;
typedef struct {
    u32 kind : 4;
    u32 packet_size_high : 4;
    u32 length : 24;
    u32 arg;
    u8 packet_size_low;
    u8 tail_0;
    u8 tail_1;
    u8 tail_2;
    s16 pad_0c;
} raw_msg;
typedef char WFSParentContextListMustBe0xc0[(int)&((WFSParentContext*)0)->list == 0xc0 ? 1 : -1];
typedef char WFSChildContextRecvPktBmpBufMustBe0xc70
        [(int)&((WFSChildContext*)0)->recv_pkt_bmp_buf == 0xc70 ? 1 : -1];
struct EmptyInit {
    EmptyInit()
    { }
};

extern "C" {
extern void MB_End(void);
extern u32 MB_GetSegmentLength(FSFile* file);
extern int MB_Init(void* work, const MBUserInfo* user, int ggid0, int ggid1, u16 tgid, int dma);
extern int MB_ReadSegment(FSFile* file, void* buf, u32 len);
extern int MB_RegisterFile(MBGameRegistry* game_reg, const void* buf);
extern int MB_SetParentCommParam(int parentMaxSize, int childMaxSize, int maxEntry);
extern int MB_StartParent(int channel);
extern void OS_GetMacAddress(void* p);
extern void OS_GetOwnerInfo(void* dst);
extern int OS_GetTickLo(void);
extern void WBT_MpChildRecvHook(int data, int length);
extern void WBT_MpParentRecvHook(int data, int length, int aid);

extern void wait_for_v_blank(void);
extern void read_touch_panel(TPData* out);
extern WMErrCode WMi_SetMPParentFlag(WMCallbackFunc callback, u32 param);

extern const char g_wbt_block_user_data[32] = { 0 };
u8 g_link_present_player_count = 1;
u8 g_link_needs_buffers __attribute__((aligned(4))) = 1;
int g_channel_measure_state = 3;

char s_force_wakeup_card_message[72]
        = "WFSi_ForceWakeupCard() called! (unknown bug has been force-recovered)\x0a";
char s_wfs_rom_archive_name[] = "rom";
u8 g_link_initialized;
u8 g_channel_measure_candidate_count;
u8 g_profile_exchange_countdown;
u8 g_link_resync_countdown;
u8 g_owner_language;
u8 g_link_mode;
u8 g_link_posted_player_count;
unsigned char g_channel_measure_done;
u8 g_link_local_player_id;
unsigned short g_link_buffer_mode;
s16 g_channel_measure_outcome;
u16 g_link_status_flags;
u16 g_parent_tgid;
unsigned short g_wireless_aid;
unsigned short g_link_channel;
unsigned short g_wireless_entry_open;
u16 g_link_handshake_passed;
unsigned short g_channel_measure_best_ratio;
int g_wfs_stat;
void* g_mb_work_buffer;
s32 g_download_play_stop_request;

WMParentParam* g_wireless_parent_param;

void* g_link_unused_buffer;
void* g_wm_system_buffer;
s32 g_download_play_parent_step;
WMBssDesc* g_parent_bss_desc;
unsigned int g_mp_send_buffer_size;
int g_wireless_target_mode;
void* g_mp_send_buffer;
unsigned int g_mp_recv_buffer_size;
void* g_mp_recv_buffer;
s32 g_download_play_unused_step;
int g_download_play_wait_released;
WMDataSharingInfo* g_data_sharing_info;
s32 g_download_play_all_bootable;
void* g_mb_segment_buffer;
WMDataSet* g_data_sharing_set;
int g_wfs_initialized;
int g_wfs_unused_flag;
int g_wfs_wakeup_card_counter;
ChannelMeasureCallback g_channel_measure_callback;
int g_wireless_status;
int g_prev_link_mode;
u8 g_download_play_child_accepted[4];
extern u8 g_download_play_child_accepted_from_aid1[];
u16 g_player_mac_addresses[4][3];
u16 g_download_play_mac_addresses[4][3];
extern u16 g_download_play_mac_addresses_from_aid1[][3];
u16 g_channel_measure_candidates[0xe];
MBGameRegistry g_link_game_registry;

u8 g_link_send_packet[0x20] __attribute__((aligned(32)));

WMParentParam g_link_parent_param_template;

MBUserInfo g_player_profiles[4];
MBUserInfo g_download_play_profiles[4];
InputLogRecord g_local_input_record;
InputLogRecord g_player_input_records[4];
char g_wfs_task_block[0x498];

extern OSThread g_wfs_task_thread;

WMStatus g_wm_status __attribute__((aligned(32)));
WFSWork g_wfs_work __attribute__((aligned(32)));
extern char g_wfs_work_context[];
extern char g_wfs_recv_msg_args[];
extern u8 g_wfs_recv_msg_packet_lows[];
extern u8 g_wfs_recv_msg_tail_bytes[];

int wireless_reset(void);
int link_poll_handshake(void);
void link_clear_handshake_latch(void);
int link_is_load_signal_raised(void);
void link_raise_load_request(void);
void link_step(void);
void link_step_local(void);
void link_step_download_play_parent(void);
void link_on_channel_measured(ChannelLevelReply* reply);
void link_on_parent_state_changed(u16 aid, u32 status, void* arg);
void link_step_wireless(void);
void* link_allocate_or_free(void* arg, unsigned int size, void* ptr);
void link_on_wfs_state_changed(int state);
void channel_measure_report(int x);
void channel_measure_set_state(int v);
void channel_measure_end_wm(void);
void channel_measure_finish(short v);
int channel_measure_measure_next(u16 channel);
void channel_measure_begin(void);
void channel_measure_wm_callback(void* arg);
int wireless_start_data_sharing(void);
int wireless_start_mp(void);
int wireless_start_connect(void);
int wireless_start_parent(void);
int wireless_set_parent_parameter(void);
int wireless_set_indication_callback(void);
int wireless_power_off(void);
int wireless_power_on(void);
int wireless_disable(void);
int wireless_enable(void);
int wireless_set_entry(void);
void wireless_on_start_mp(void* arg);
void wireless_on_start_connect(void* arg);
void wireless_on_start_parent(void* arg);
void wireless_on_set_parent_parameter(void* arg);
void wireless_on_reset(void* arg);
void wireless_on_indication(void* arg);
void wireless_on_power_off(void* arg);
void wireless_on_power_on(void* arg);
void wireless_on_disable(void* arg);
void wireless_on_enable(void* arg);
void wireless_on_set_entry(void* arg);
void wireless_reload_parent_param(void);
void* wireless_get_shared_data(unsigned short aid);
int wireless_step_data_sharing(unsigned char* send_data, unsigned short* out);
int wireless_get_aid(void);
int wireless_get_status(void);
void wireless_shutdown(void);
void wireless_start_as_child(void);
void wireless_start_as_parent(void);
void link_allocate_buffers(unsigned short arg);
void WFS_EnableSync(u32 val_value);
int WFS_GetCurrentBitmap(void);
int WFS_GetStatus(void);
void WFS_End(void);
void WFS_Start(void);
void wf_si_on_child_system_callback(void* arg);
void wf_si_realloc_bitmap(WFSChildContext* child, int num_items);
void wf_si_on_parent_system_callback(void* arg);
void WFSi_ForceWakeupCard(void);
void wf_si_port_callback(void* arg);
void wf_si_on_set_mp_data_done(void* arg);
void wf_si_set_mp_data(void);
void wf_si_read_request(FSFile* file);
void wf_si_from_busy_to_free(WFSParentContext* parent_ctx, WFSiFileList* item);
void wf_si_from_alive_to_busy(WFSParentContext* parent_ctx, WFSiFileList* item);
void wf_si_from_busy_to_alive(WFSParentContext* parent_ctx, WFSiFileList* item);
WFSiFileList* wf_si_from_free_to_busy(WFSParentContext* parent_ctx);
void wf_si_move_list(WFSiFileList** from, WFSiFileList** to, WFSiFileList* item);
WFSiFileList* wf_si_find_alive_for_id(WFSParentContext* parent_ctx, int blockId);
WFSiFileList* wf_si_find_busy(WFSParentContext* parent_ctx, int offset, int size);
WFSiFileList* wf_si_find_alive(WFSParentContext* parent_ctx, int offset, int size);
void wf_si_send_open_ack(char* context, WFSiFileList* item, int);
void wf_si_send_ack(void);
void wf_si_on_send_message_done(void* arg);
void wf_si_end_task_thread(void);
void wf_si_create_task_thread(void);
void wf_si_task_thread(void);
void wf_si_notify_busy(void);
int wf_si_replace_rom_archive(int* cursor);
void wf_si_load_tables(void);
int wf_si_rom_archive_proc(FSFile* self, int sel);
int wf_si_write_rom_callback(FSArchive* p_arc, const void* src, u32 pos, u32 size);
int wf_si_read_rom_callback(FSArchive* p_arc, void* dst, u32 pos, u32 size);
int mac_address_is_zero(unsigned short* o);
int mac_address_equals(unsigned short* a, unsigned short* b);
void wait_for_v_blank_veneer(void);
u64 tick_get_microseconds(void);
u64 tick_get_milliseconds(void);
void OS_InitTick_Veneer(void);

void WFS_Init(
        int is_parent,
        int port,
        void (*stateCallback)(int),
        void* (*allocFunc)(void* arg, unsigned int size, void* ptr),
        void* allocArg
);

void OS_InitTick_Veneer(void)
{
    OS_InitTick();
}

u64 tick_get_milliseconds(void)
{
    return OS_GetTick() * TICK_PRESCALER / (HW_SYSTEM_CLOCK / MILLIS_PER_SECOND);
}

u64 tick_get_microseconds(void)
{
    return OS_GetTick() * (TICK_PRESCALER * MILLIS_PER_SECOND) / (HW_SYSTEM_CLOCK / MILLIS_PER_SECOND);
}

void wait_for_v_blank_veneer(void)
{
    wait_for_v_blank();
}

int mac_address_equals(unsigned short* a, unsigned short* b)
{
    int index;
    for (index = 0; index < LINK_MAC_SIZE / 2; index++) {
        if (a[index] != b[index])
            return 0;
    }
    return 1;
}

int mac_address_is_zero(unsigned short* o)
{
    int index;
    for (index = 0; index < LINK_MAC_SIZE / 2; index++) {
        if (o[index] != 0)
            return 0;
    }
    return 1;
}

int wf_si_read_rom_callback(FSArchive* p_arc, void* dst, u32 pos, u32 size)
{
    MI_CpuCopy8((const void*)pos, dst, size);
    return 0;
}

int wf_si_write_rom_callback(FSArchive* p_arc, const void* src, u32 pos, u32 size)
{
    return 1;
}

int wf_si_rom_archive_proc(FSFile* self, int sel)
{
    switch (sel) {
        case 0:
            if (g_wfs_work.state != WFS_STATE_READY)
                return FS_RESULT_ERROR;
            if (self->arg.readfile.len == 0)
                return 0;
            wf_si_read_request(self);
            return FS_RESULT_PROC_ASYNC;
        case 1:
            return FS_RESULT_UNSUPPORTED;
        default:
            return FS_RESULT_PROC_UNKNOWN;
    }
}

void wf_si_load_tables(void)
{
    int sizes[WFS_NUM_ROM_REGIONS];
    const CARDRomRegion* ptrs[WFS_NUM_ROM_REGIONS];
    FSFile file;
    u32 start_len;
    void* fp;
    int index;

    ptrs[0] = CARD_GetRomRegionFAT();
    ptrs[1] = CARD_GetRomRegionFNT();
    ptrs[2] = CARD_GetRomRegionOVT(MI_PROCESSOR_ARM9);
    ptrs[3] = CARD_GetRomRegionOVT(MI_PROCESSOR_ARM7);

    start_len = 0;
    start_len += sizeof(u32);
    index = 0;
    do {
        sizes[index] = (ptrs[index]->length + WFS_ROM_ALIGN_MASK) & ~WFS_ROM_ALIGN_MASK;
        start_len += sizes[index] + sizeof(u32);
        index++;
    } while (index < WFS_NUM_ROM_REGIONS);

    fp = wf_si_alloc(start_len);

    if (g_wfs_work.m_is_parent != 0) {
        FSArchive* sb;
        char* buf;
        int rounded_size;
        int inner;

        sb = FS_FindArchive(s_wfs_rom_archive_name, WFS_ROM_ARCHIVE_NAME_LEN);
        buf = (char*)&((wfs_table_block*)fp)->fat;
        FS_InitFile(&file);
        inner = 0;

        do {
            const CARDRomRegion* p = ptrs[inner];
            int orig_size = p->length;
            int rom_offset;
            int end;

            rounded_size = sizes[inner];
            *(int*)buf = orig_size;
            buf += sizeof(int);
            rom_offset = p->offset;
            end = rounded_size + rom_offset;
            FS_OpenFileDirect(&file, sb, rom_offset, end, -1);
            FS_ReadFile(&file, buf, rounded_size);
            FS_CloseFile(&file);
            buf += rounded_size;
            inner++;
        } while (inner < WFS_NUM_ROM_REGIONS);

        {
            Entry* entries = (Entry*)((wfs_table_block*)fp)->fat.data;
            int count = ptrs[0]->length >> 3;
            u32 max = start_len;
            int k;
            k = 0;
            if (count > 0) {
                do {
                    u32 difference = (u32)entries[k].end - (u32)entries[k].start;
                    if (max < difference)
                        max = difference;
                    k++;
                } while (k < count);
            }
            *(int*)fp = max;
        }

        DC_FlushRange(fp, start_len);
        DC_WaitWriteBufferEmpty();
    }

    g_wfs_work.table = fp;
    g_wfs_work.table_size = start_len;
}

int wf_si_replace_rom_archive(int* cursor)
{
    int archive_size;
    FSArchive* h;
    int region;
    struct Pair arr[WFS_NUM_ROM_REGIONS];

    h = FS_FindArchive(s_wfs_rom_archive_name, WFS_ROM_ARCHIVE_NAME_LEN);
    FS_UnloadArchive(h);
    FS_SetArchiveProc(h, &wf_si_rom_archive_proc, -1);
    archive_size = *cursor;
    cursor++;
    for (region = 0; region < WFS_NUM_ROM_REGIONS; region++) {
        arr[region].data = cursor + 1;
        arr[region].size = *cursor;
        cursor = (int*)((char*)arr[region].data
                        + ((arr[region].size + WFS_ROM_ALIGN_MASK) & ~WFS_ROM_ALIGN_MASK));
    }
    FS_LoadArchive(
            h,
            0,
            (u32)arr[0].data,
            arr[0].size,
            (u32)arr[1].data,
            arr[1].size,
            &wf_si_read_rom_callback,
            &wf_si_write_rom_callback
    );
    FS_AttachOverlayTable(MI_PROCESSOR_ARM9, arr[2].data, arr[2].size);
    FS_AttachOverlayTable(MI_PROCESSOR_ARM7, arr[3].data, arr[3].size);
    return archive_size;
}

void wf_si_notify_busy(void)
{
    OS_WakeupThreadDirect(&g_wfs_task_thread);
}

void wf_si_task_thread(void)
{
    int index;
    WFSiFileList* item;
    FSArchive* arc = FS_FindArchive(s_wfs_rom_archive_name, WFS_ROM_ARCHIVE_NAME_LEN);
    WFSWork* work = &g_wfs_work;
    char* base = g_wfs_work_context;

    while (1) {
        OSIntrMode saved_irq = OS_DisableInterrupts();
        WFSParentContext* parent_ctx = (WFSParentContext*)base;
        item = parent_ctx->busy_list;
        while (item == 0) {
            if (work->state == 0) {
                OS_RestoreInterrupts(saved_irq);
                return;
            }
            OS_SleepThread(0);
            item = parent_ctx->busy_list;
        }
        OS_RestoreInterrupts(saved_irq);

        if (item->stat == 1) {
            FS_OpenFileDirect(&item->file, arc, item->rom_source, item->rom_source + item->rom_len, item->own_id);
            index = 0;
            {
                int val_value = 0;
                char* ptr = (char*)item->cache;
                for (; index < WFS_NUM_CACHE_PAGES; index++) {
                    item->page[index] = val_value;
                    FS_ReadFile(&item->file, ptr, WFS_PAGE_SIZE);
                    val_value += WFS_PAGE_SIZE;
                    ptr += WFS_PAGE_SIZE;
                }
            }
            item->ack_seq = 0;
            item->last_page = WFS_NUM_CACHE_PAGES - 1;
            item->busy_page = WFS_NUM_CACHE_PAGES;
            saved_irq = OS_DisableInterrupts();
            wf_si_send_open_ack(base, item, 1);
            OS_RestoreInterrupts(saved_irq);
        } else {
            FS_CloseFile(&item->file);
            saved_irq = OS_DisableInterrupts();
            wf_si_from_busy_to_free(parent_ctx, item);
            OS_RestoreInterrupts(saved_irq);
        }
    }
}

void wf_si_create_task_thread(void)
{
    wf_si_task* blk = (wf_si_task*)g_wfs_task_block;
    blk->thread_queue = 0;
    OS_CreateThread(
            &blk->thread,
            (void (*)(void*))wf_si_task_thread,
            blk,
            blk->stack + sizeof(blk->stack),
            sizeof(blk->stack),
            WFS_TASK_THREAD_PRIORITY
    );
    OS_WakeupThreadDirect(&blk->thread);
}

void wf_si_end_task_thread(void)
{
    wf_si_task* blk = (wf_si_task*)g_wfs_task_block;
    if (OS_IsThreadTerminated(&blk->thread))
        return;
    do {
        OS_WakeupThreadDirect(&blk->thread);
        OS_JoinThread(&blk->thread);
    } while (!OS_IsThreadTerminated(&blk->thread));
}

void wf_si_on_send_message_done(void* arg)
{
    WFSWork* g = &g_wfs_work;
    if (g->state == 0)
        return;
    if (g->m_is_parent == 0)
        return;
    {
        WFSParentContext* s = &g->context.parent;
        s->msg_busy = 0;
        wf_si_send_ack();
    }
}

void wf_si_send_ack(void)
{
    WFSParentContext* parent_ctx = &FILE_SHARE_WORK->context.parent;
    WFSiMessage resize_msg;
    WFSiMessage reply_msg;

    if (g_wfs_work.m_is_parent == 0) {
        return;
    }
    if (parent_ctx->msg_busy != 0) {
        return;
    }

    parent_ctx->ack_bitmap &= parent_ctx->all_bitmap;
    parent_ctx->sync_bitmap &= parent_ctx->all_bitmap;
    parent_ctx->busy_bitmap &= parent_ctx->all_bitmap;
    parent_ctx->deny_bitmap &= parent_ctx->all_bitmap;

    if (parent_ctx->is_changing != 0 && parent_ctx->busy_count == 0) {
        int new_size = parent_ctx->new_packet_size;
        int child_size = g_wfs_work.child_packet_size;
        int children;

        parent_ctx->is_changing = 0;
        g_wfs_work.parent_packet_size = new_size;
        WBT_SetPacketSize(new_size, child_size);

        children = parent_ctx->deny_bitmap;
        if (children == 0) {
            return;
        }
        resize_msg.type = 1;
        resize_msg.flag = 0;
        resize_msg.arg = 0;
        resize_msg.pck_h = (u8)(g_wfs_work.parent_packet_size >> 8);
        resize_msg.pck_l = (u8)g_wfs_work.parent_packet_size;
        WBT_PutUserData(children, &resize_msg, WBT_SIZE_USER_DATA, wf_si_on_send_message_done);
        parent_ctx->msg_busy = 1;
        parent_ctx->deny_bitmap = 0;
    } else {
        int mask;
        WFSiMessage* first_msg;
        int is_grouped;
        int index;
        int group_bits;
        int bit;
        WFSiMessage* message;
        u8 kind;
        int packet_size;
        s32 sound_file_id;

        mask = parent_ctx->ack_bitmap;
        if (mask == 0) {
            return;
        }
        group_bits = parent_ctx->sync_bitmap;
        first_msg = 0;
        is_grouped = (group_bits != 0 && group_bits == (group_bits & mask));
        if (is_grouped) {
            mask = group_bits;
        } else {
            mask &= ~group_bits;
        }

        message = (WFSiMessage*)parent_ctx->recv_msg;
        index = 0;
        for (;;) {
            bit = 1 << index;
            if (bit > mask) {
                break;
            }
            if (bit & mask) {
                if (first_msg == 0) {
                    first_msg = message;
                } else if (first_msg->type != message->type || first_msg->arg != message->arg) {
                    mask &= ~bit;
                }
            }
            message++;
            index++;
        }

        if (is_grouped && mask != group_bits) {
            parent_ctx->sync_bitmap = 0;
        }
        if (first_msg == 0) {
            return;
        }

        switch (first_msg->type) {
            case 0:
                first_msg->type = 1;
                break;
            case WFS_MSG_RELEASE_REQUEST:
                first_msg->type = WFS_MSG_RELEASE_REPLY;
                parent_ctx->busy_bitmap &= ~mask;
                break;
        }

        kind = first_msg->type;
        sound_file_id = first_msg->arg;
        packet_size = g_wfs_work.parent_packet_size;
        reply_msg.type = kind;
        reply_msg.flag = 1;
        reply_msg.arg = sound_file_id;
        reply_msg.pck_h = (u8)(packet_size >> 8);
        reply_msg.pck_l = (u8)packet_size;
        WBT_PutUserData(mask, &reply_msg, WBT_SIZE_USER_DATA, wf_si_on_send_message_done);
        parent_ctx->msg_busy = 1;
        parent_ctx->ack_bitmap &= ~mask;
    }
}

void wf_si_send_open_ack(char* context, WFSiFileList* item, int)
{
    OSIntrMode saved = OS_DisableInterrupts();
    int mask;

    if (g_wfs_work.state != 0) {
        int bit;
        int* q = &((WFSParentContext*)context)->ack_bitmap;
        mask = item->req_bitmap;
        item->req_bitmap = 0;
        *q |= mask;
        if (item->ref_value <= 0) {
            unsigned int difference = FS_GetLength(&item->file);
            int sound_file_id = item->own_id;
            WBT_RegisterBlock(
                    &item->info,
                    sound_file_id,
                    g_wbt_block_user_data,
                    (difference <= WFS_PAGE_SIZE) ? item->cache[0] : 0,
                    difference,
                    0
            );
            wf_si_from_busy_to_alive((WFSParentContext*)context, item);
        }
        for (bit = 0;; bit++) {
            if ((1 << bit) > mask) {
                break;
            }
            if ((1 << bit) & mask) {
                item->ref_value++;
                ((WFSiMessage*)context)->arg = item->own_id;
            }
            context += sizeof(WFSiMessage);
        }
    }
    OS_RestoreInterrupts(saved);
}

WFSiFileList* wf_si_find_alive(WFSParentContext* parent_ctx, int offset, int size)
{
    WFSiFileList* item = parent_ctx->alive_list;
    if (item == 0)
        return item;
    do {
        if (item->stat == WFS_NODE_READY && offset == item->file.prop.file.top
            && size == FS_GetLength(&item->file))
            return item;
        item = item->next;
    } while (item != 0);
    return item;
}

WFSiFileList* wf_si_find_busy(WFSParentContext* parent_ctx, int offset, int size)
{
    WFSiFileList* item;
    item = parent_ctx->busy_list;
    while (item != 0) {
        if (item->stat == 1 && item->rom_source == offset && item->rom_len == size) {
            break;
        }
        item = item->next;
    }
    if (item == 0) {
        item = wf_si_from_free_to_busy(parent_ctx);
        item->ref_value = 0;
        item->rom_source = offset;
        item->rom_len = size;
        wf_si_notify_busy();
    }
    return item;
}

WFSiFileList* wf_si_find_alive_for_id(WFSParentContext* parent_ctx, int blockId)
{
    WFSiFileList* item = parent_ctx->alive_list;
    if (item == 0)
        return item;
    do {
        if (item->stat == WFS_NODE_READY && item->info.data_info.id == blockId)
            return item;
        item = item->next;
    } while (item != 0);
    return item;
}

void wf_si_move_list(WFSiFileList** from, WFSiFileList** to, WFSiFileList* item)
{
    OSIntrMode saved = OS_DisableInterrupts();
    WFSiFileList* current = *from;
    if (current == item) {
        *from = item->next;
        item->next = *to;
        *to = item;
    } else {
        while (current != 0) {
            if (current->next != item)
                break;
            current->next = item->next;
            item->next = *to;
            *to = item;
            break;
        }
    }
    OS_RestoreInterrupts(saved);
}

WFSiFileList* wf_si_from_free_to_busy(WFSParentContext* parent_ctx)
{
    WFSiFileList* item;
    item = parent_ctx->free_list;
    wf_si_move_list(&parent_ctx->free_list, &parent_ctx->busy_list, item);
    item->stat = 1;
    parent_ctx->busy_count += 1;
    return item;
}

void wf_si_from_busy_to_alive(WFSParentContext* parent_ctx, WFSiFileList* item)
{
    wf_si_move_list(&parent_ctx->busy_list, &parent_ctx->alive_list, item);
    item->stat = WFS_NODE_READY;
}

void wf_si_from_alive_to_busy(WFSParentContext* parent_ctx, WFSiFileList* item)
{
    wf_si_move_list(&parent_ctx->alive_list, &parent_ctx->busy_list, item);
    item->stat = WFS_NODE_RELEASING;
}

void wf_si_from_busy_to_free(WFSParentContext* parent_ctx, WFSiFileList* item)
{
    wf_si_move_list(&parent_ctx->busy_list, &parent_ctx->free_list, item);
    item->stat = 0;
    parent_ctx->busy_count -= 1;
}

void wf_si_read_request(FSFile* file)
{
    open_request m;
    int packet_size;
    int len;
    int pos;
    wf_si_realloc_bitmap(&g_wfs_work.context.child, file->arg.readfile.len);
    g_wfs_work.target_file = file;
    len = file->arg.readfile.len;
    pos = file->prop.file.pos;
    m.kind = 0;
    m.length = len;
    packet_size = g_wfs_work.parent_packet_size;
    m.offset = pos;
    m.packet_size_high = (packet_size >> 8) & 0xff;
    m.packet_size_low = (u8)packet_size;
    WBT_PutUserData(1, &m, WBT_SIZE_USER_DATA, wf_si_on_send_message_done);
}

void wf_si_set_mp_data(void)
{
    WFSWork* work = &g_wfs_work;
    int is_parent = work->m_is_parent;
    u16 packet_size;
    u16 sent;
    if (is_parent != 0)
        packet_size = (u16)work->parent_packet_size;
    else
        packet_size = (u16)work->child_packet_size;
    if (work->send_idle == 0)
        return;
    {
        unsigned char* sub = work->send_buf;
        if (is_parent != 0)
            sent = WBT_MpParentSendHook(sub, packet_size);
        else
            sent = WBT_MpChildSendHook(sub, packet_size);
        work->is_running = WM_SetMPDataToPort(
                                   wf_si_on_set_mp_data_done,
                                   (u16*)sub,
                                   sent,
                                   WFS_SEND_ALL_AIDS,
                                   work->port,
                                   WM_PRIORITY_LOW
                           )
                == WM_ERRCODE_OPERATING;
    }
    work->send_idle = g_wfs_work.is_running == 0;
}

void wf_si_on_set_mp_data_done(void* arg)
{
    WFSWork* g = &g_wfs_work;
    if (g->state == 0)
        return;
    g->send_idle = 1;
    wf_si_send_ack();
    wf_si_set_mp_data();
}

void wf_si_port_callback(void* arg)
{
    WMPortRecvCallback* cb = (WMPortRecvCallback*)arg;
    WFSWork* g = FILE_SHARE_WORK;
    WFSParentContext* base = &g->context.parent;

    if (g->state == 0)
        return;

    switch (cb->state) {
        case WM_STATECODE_CONNECTED:
            if (g->m_is_parent == 0)
                return;
            if (g->is_running != 0)
                return;
            wf_si_set_mp_data();
            return;
        case WM_STATECODE_DISCONNECTED:
            if (g->m_is_parent == 0)
                return;
            base->all_bitmap &= ~(1 << cb->aid);
            return;
        case WM_STATECODE_PORT_RECV: {
            s32 data = (s32)cb->data;
            u32 length = cb->length;
            if (g->m_is_parent != 0) {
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

void WFSi_ForceWakeupCard(void)
{
    OSIntrMode state;
    u32 irq_enable;
    u32 irq_flags;

    state = OS_DisableInterrupts();
    irq_enable = REG_IE;
    irq_flags = REG_IF;

    if ((irq_flags & OS_IE_CARD_DATA) && !(irq_enable & OS_IE_CARD_DATA)) {
        OS_EnableIrqMask(OS_IE_CARD_DATA);
        OS_PutString(s_force_wakeup_card_message);
        g_wfs_stat = 0x80000000;
    }

    OS_RestoreInterrupts(state);
}

void wf_si_on_parent_system_callback(void* arg)
{
    int aid;
    int type;
    u32 msg_offset;
    WFSiFileList* p;
    WBTPrepareSendDataCallback* prepare;
    WBTCommand* cmd = (WBTCommand*)arg;

    aid = WBT_AidbitmapToAid(cmd->peer_bmp);
    if (cmd->command != WBT_CMD_SYSTEM_CALLBACK)
        return;

    type = cmd->event;

    switch (type) {
        case WBT_CMD_REQ_SYNC:
            break;

        case WBT_CMD_REQ_GET_BLOCK_DONE:
            break;

        case WBT_CMD_REQ_USER_DATA: {
            msg_offset = aid * sizeof(WFSiMessage);
            raw_msg* m = (raw_msg*)cmd->u.user_data.data;
            char* base = g_wfs_work_context;
            WFSParentContext* parent_ctx = (WFSParentContext*)base;
            int kind;

            *(int*)(base + msg_offset) = *(int*)m;
            *(int*)(g_wfs_recv_msg_args + msg_offset) = m->arg;
            g_wfs_recv_msg_packet_lows[msg_offset] = m->packet_size_low;
            {
                u8* dst_bytes = g_wfs_recv_msg_tail_bytes;
                u8* tail = dst_bytes + msg_offset;
                u8 tail_0 = m->tail_0;
                u8 tail_1 = m->tail_1;
                dst_bytes = dst_bytes ? dst_bytes : dst_bytes;
                dst_bytes[msg_offset] = tail_0;
                tail[1] = tail_1;
                tail[2] = m->tail_2;
            }

            kind = m->kind;

            switch (kind) {
                case 0: {
                    u32 length = m->length;
                    u32 offset = m->arg;
                    int packet_size = (m->packet_size_high << 8) | m->packet_size_low;

                    if (parent_ctx->is_changing != 0 || packet_size != g_wfs_work.parent_packet_size) {
                        parent_ctx->is_changing = 1;
                        parent_ctx->deny_bitmap |= (1 << aid);
                        parent_ctx->busy_bitmap |= (1 << aid);
                    } else {
                        WFSiFileList* p = wf_si_find_alive(parent_ctx, offset, length);

                        if (p != 0) {
                            parent_ctx->ack_bitmap |= (1 << aid);
                            *(int*)(base + msg_offset + 4) = p->own_id;
                            p->ref_value += 1;
                        } else {
                            WFSiFileList* q = wf_si_find_busy(parent_ctx, offset, length);
                            q->req_bitmap |= (1 << aid);
                        }

                        parent_ctx->busy_bitmap |= (1 << aid);
                    }
                    break;
                }
                case WFS_MSG_RELEASE_REQUEST: {
                    OSIntrMode saved = OS_DisableInterrupts();
                    WFSiFileList* p;

                    parent_ctx->ack_bitmap |= (1 << aid);
                    p = wf_si_find_alive_for_id((WFSParentContext*)base, m->arg);

                    if (p != 0) {
                        p->ref_value -= 1;
                        if (p->ref_value <= 0) {
                            p->req_bitmap = 0;
                            WBT_UnregisterBlock(m->arg);
                            wf_si_from_alive_to_busy((WFSParentContext*)base, p);
                            wf_si_notify_busy();
                        }
                    }

                    OS_RestoreInterrupts(saved);
                    break;
                }
            }

            break;
        }

        case WBT_CMD_PREPARE_SEND_DATA: {
            char* base = g_wfs_work_context;
            int key;

            prepare = &cmd->u.prepare_send_data;
            key = prepare->block_id;
            int own_packet_size, sent_seq, next_seq;
            int index;

            g_wfs_wakeup_card_counter += 1;
            if (g_wfs_wakeup_card_counter >= WFS_WAKEUP_CARD_FRAMES) {
                WFSi_ForceWakeupCard();
                g_wfs_wakeup_card_counter = 0;
            }

            prepare->data_ptr = 0;
            p = wf_si_find_alive_for_id((WFSParentContext*)base, key);
            if (p == 0)
                break;

            own_packet_size = prepare->own_packet_size;
            sent_seq = p->ack_seq;
            next_seq = prepare->block_seq_no;

            if (p->busy_page != WFS_NUM_CACHE_PAGES) {
                if (!FS_IsBusy(&p->file))
                    p->busy_page = WFS_NUM_CACHE_PAGES;
            }

            {
                int sent_pos = own_packet_size * sent_seq;
                int busy_page;

                p->ack_seq = next_seq;
                busy_page = p->busy_page;

                for (index = 0; index < WFS_NUM_CACHE_PAGES; index++) {
                    if (index != busy_page) {
                        int rem = sent_pos - p->page[index];
                        if (rem >= 0 && rem + own_packet_size <= WFS_PAGE_SIZE) {
                            prepare->block_seq_no = sent_seq;
                            prepare->data_ptr = p->cache[index] + rem;
                            g_wfs_wakeup_card_counter = 0;
                            break;
                        }
                    }
                }
            }

            if (p->busy_page != WFS_NUM_CACHE_PAGES)
                break;

            {
                int inner;
                int next_pos = own_packet_size * next_seq;

                for (inner = 0; inner < WFS_NUM_CACHE_PAGES; inner++) {
                    int rem = next_pos - p->page[inner];

                    if (rem >= 0 && rem + own_packet_size <= WFS_PAGE_SIZE)
                        break;
                }

                if (inner < WFS_NUM_CACHE_PAGES)
                    break;

                {
                    int nxt = p->last_page;
                    int masked;

                    do {
                        nxt++;
                        if (nxt >= WFS_NUM_CACHE_PAGES)
                            nxt = 0;
                    } while (nxt == index);

                    p->last_page = nxt;
                    p->busy_page = nxt;
                    masked = next_pos & -WFS_PAGE_ALIGN;
                    p->page[nxt] = masked;
                    FS_SeekFile(&p->file, masked, FS_SEEK_SET);
                    FS_ReadFileAsync(&p->file, p->cache[nxt], WFS_PAGE_SIZE);
                }
            }

            break;
        }
    }
}

void wf_si_realloc_bitmap(WFSChildContext* child, int num_items)
{
    void* work;
    unsigned int size;
    if (num_items < 0) {
        num_items = child->max_file_size;
        child->max_file_size = 0;
    }
    if ((unsigned int)child->max_file_size >= (unsigned int)num_items)
        return;
    child->max_file_size = num_items;
    wf_si_free(child->recv_pkt_bmp_buf);
    {
        u32 payload = g_wfs_work.parent_packet_size - 0xe;
        size = (child->max_file_size + payload - 1) / payload;
    }
    size = ((size + 0x1f) >> 2) << 4;
    work = wf_si_alloc(size);
    child->recv_pkt_bmp_buf = work;
    child->recv_buf_packet_bmp_table[0] = child->recv_pkt_bmp_buf;
}

void wf_si_on_child_system_callback(void* arg)
{
    WBTCommand* cmd = (WBTCommand*)arg;
    int aid = WBT_AidbitmapToAid(cmd->peer_bmp);
    WFSChildContext* child = &g_wfs_work.context.child;
    switch (cmd->command) {
        case WBT_CMD_REQ_SYNC:
            if (cmd->target_bmp != 0) {
                return;
            }
            g_wfs_work.parent_packet_size = cmd->u.sync.peer_packet_size + WFS_PACKET_OVERHEAD;
            g_wfs_work.child_packet_size = cmd->u.sync.my_packet_size + WFS_PACKET_OVERHEAD;
            if (g_wfs_work.state != WFS_STATE_READY) {
                WBT_GetBlockInfo(1, 0, child->block_info_table, wf_si_on_child_system_callback);
                return;
            }
            if (g_wfs_work.target_file != 0) {
                wf_si_read_request(g_wfs_work.target_file);
            }
            return;

        case WBT_CMD_REQ_GET_BLOCKINFO:
            child->recv_buf_table[aid] = g_wfs_work.table;
            WBT_GetBlock(
                    1,
                    WFS_TABLE_BLOCK_ID,
                    child->recv_buf_table,
                    g_wfs_work.table_size,
                    child->recv_buf_packet_bmp_table,
                    wf_si_on_child_system_callback
            );
            return;

        case WBT_CMD_REQ_GET_BLOCK:
            if (cmd->target_bmp != 0) {
                return;
            }
            if (g_wfs_work.state != WFS_STATE_READY) {
                DC_FlushRange(g_wfs_work.table, g_wfs_work.table_size);
                wf_si_replace_rom_archive((int*)g_wfs_work.table);
                g_wfs_work.state = WFS_STATE_READY;
                if (g_wfs_work.m_state_func != 0) {
                    g_wfs_work.m_state_func(0);
                }
                return;
            }
            {
                WFSiMessage message;
                u32 region = child->block_id;
                int packet_size;
                message.type = WFS_MSG_RELEASE_REQUEST;
                message.flag = 1;
                packet_size = g_wfs_work.parent_packet_size;
                message.arg = region;
                message.pck_h = (u8)(packet_size >> 8);
                message.pck_l = (u8)packet_size;
                WBT_PutUserData(1, &message, WBT_SIZE_USER_DATA, wf_si_on_send_message_done);
            }
            return;

        case WBT_CMD_SYSTEM_CALLBACK: {
            WFSiMessage* m;
            if (cmd->event != WBT_CMD_REQ_USER_DATA) {
                return;
            }
            m = (WFSiMessage*)cmd->u.user_data.data;
            switch (m->type) {
                case 1:
                    if (m->flag == 0) {
                        WBT_RequestSync(1, wf_si_on_child_system_callback);
                        return;
                    }
                    child->block_id = m->arg;
                    child->recv_buf_table[aid] = g_wfs_work.target_file->arg.readfile.dst;
                    WBT_GetBlock(
                            1,
                            child->block_id,
                            child->recv_buf_table,
                            g_wfs_work.target_file->arg.readfile.len,
                            child->recv_buf_packet_bmp_table,
                            wf_si_on_child_system_callback
                    );
                    return;

                case WFS_MSG_RELEASE_REPLY: {
                    FSFile* p = g_wfs_work.target_file;
                    FSArchive* arc = p->arc;
                    g_wfs_work.target_file = 0;
                    p->prop.file.pos += p->arg.readfile.len;
                    FS_NotifyArchiveAsyncEnd(arc, FS_RESULT_SUCCESS);
                    return;
                }
            }

            return;
        }
    }
}

static inline void flush_file_share_area(char* base, unsigned int size)
{
    DC_FlushRange(base, size);
}

void WFS_Init(
        int is_parent,
        int port,
        void (*stateCallback)(int),
        void* (*allocFunc)(void* arg, unsigned int size, void* ptr),
        void* allocArg
)
{
    WFSWork* wfs_state = &g_wfs_work;
    OSIntrMode state = OS_DisableInterrupts();
    if (g_wfs_initialized != 0) {
        OS_RestoreInterrupts(state);
    } else {
        g_wfs_initialized = 1;
        OS_RestoreInterrupts(state);

        wfs_state->m_is_parent = is_parent;
        wfs_state->port = port;
        wfs_state->send_idle = 0;
        wfs_state->is_running = 0;
        wfs_state->state = 1;
        wfs_state->m_state_func = stateCallback;
        wfs_state->alloc_func = allocFunc;
        wfs_state->alloc_arg = allocArg;
        wfs_state->target_file = 0;
        wfs_state->table_size = 0;
        wfs_state->table = 0;
        wfs_state->parent_packet_size = 0;
        wfs_state->child_packet_size = WFS_PACKET_OVERHEAD;
        g_wfs_unused_flag = 0;
        if (WM_SetPortCallback((u16)port, wf_si_port_callback, 0) != 0)
            OS_Terminate();
        FS_Init(FS_DMA_NOT_USE);

        if (wfs_state->m_is_parent != 0) {
            {
                char* base = (char*)&wfs_state->context;
                WFSiFileList* item;
                WFSiFileList* next;
                WFSiFileList* saved;
                char* zero;
                WFSiFileList* end;
                flush_file_share_area(base, sizeof(WFSParentContext));
                DC_WaitWriteBufferEmpty();
                WFSParentContext* nodes = (WFSParentContext*)base;
                saved = nodes->list;
                zero = 0;
                item = saved;
                next = item + 1;
                end = ((int)next & 1) ? nodes->list + WFS_NUM_NODES : nodes->list + WFS_NUM_NODES;
                nodes->free_list = saved;
                if (next < end) {
                    do {
                        item->next = item + 1;
                        FS_InitFile(&item->file);
                        item->ref_value = (int)zero;
                        item->stat = (int)zero;
                        item->own_id = (((int)item + 0xcc00cc0) - (int)saved) / FILE_SHARE_NODE_SIZE;
                        item += 1;
                    } while (item + 1 < end);
                }
                item->next = 0;
                WFSParentContext* parent_ctx = (WFSParentContext*)base;
                parent_ctx->sync_bitmap = 0;
                parent_ctx->ack_bitmap = 0;
                parent_ctx->msg_busy = 0;
                parent_ctx->alive_list = 0;
                parent_ctx->busy_list = 0;
                wfs_state->parent_packet_size = WFS_PARENT_PACKET_SIZE;
                parent_ctx->all_bitmap = 1;
                parent_ctx->busy_bitmap = 0;
                parent_ctx->is_changing = 0;
                parent_ctx->deny_bitmap = 0;
                parent_ctx->busy_count = 0;
                parent_ctx->new_packet_size = wfs_state->parent_packet_size;
                flush_file_share_area(base, sizeof(WFSParentContext));
                DC_WaitWriteBufferEmpty();
                WBT_InitParent(wfs_state->parent_packet_size, wfs_state->child_packet_size, wf_si_on_parent_system_callback);
                wf_si_load_tables();
            }
            {
                WFSParentContext* parent_ctx = &wfs_state->context.parent;
                WFSiFileList* nd;
                nd = parent_ctx->free_list;
                parent_ctx->free_list = nd->next;
                MI_CpuClear8(nd, FILE_SHARE_NODE_SIZE);

                WBT_RegisterBlock(
                        &nd->info,
                        WFS_TABLE_BLOCK_ID,
                        g_wbt_block_user_data,
                        wfs_state->table,
                        g_wfs_work.table_size,
                        0
                );
                nd->next = parent_ctx->alive_list;
                parent_ctx->alive_list = nd;
                nd->ref_value = 1;
                wf_si_create_task_thread();
            }
        } else {
            char* base = (char*)&wfs_state->context;
            WFSChildContext* arr = (WFSChildContext*)base;
            int index;
            char* p;
            flush_file_share_area(base, sizeof(WFSChildContext));
            DC_WaitWriteBufferEmpty();
            p = base + WFS_CHILD_BLOCK_INFO_OFFSET;
            for (index = 0; index < WFS_NUM_AIDS; index++) {
                arr->block_info_table[index] = p;
                arr->recv_buf_table[index] = 0;
                arr->recv_buf_packet_bmp_table[index] = 0;
                p += WFS_BLOCK_INFO_SIZE;
            }
            arr->recv_pkt_bmp_buf = 0;
            arr->block_id = 0;
            wfs_state->parent_packet_size = WFS_CHILD_INIT_PACKET_SIZE;
            arr->max_file_size = WFS_MAX_FILE_SIZE;
            wf_si_realloc_bitmap(arr, -1);
            wfs_state->parent_packet_size = 0;
            wf_si_load_tables();
            wf_si_realloc_bitmap(arr, g_wfs_work.table_size);
            flush_file_share_area(base, sizeof(WFSChildContext));
            DC_WaitWriteBufferEmpty();
            WBT_InitChild(wf_si_on_child_system_callback);
        }
    }
    OS_RestoreInterrupts(state);
}

void WFS_Start(void)
{
    int old;
    g_wfs_stat = 1;
    old = g_wfs_work.m_is_parent;
    g_wfs_work.send_idle = 1;
    if (old == 0) {
        WFSChildContext* child = &g_wfs_work.context.child;
        WM_ReadStatus(&child->status);
        WBT_SetOwnAid(child->status.aid);
        WBT_RequestSync(1, wf_si_on_child_system_callback);
    } else {
        void (*fn)(int);
        g_wfs_work.state = WFS_STATE_READY;
        fn = g_wfs_work.m_state_func;
        if (fn != 0) {
            fn(0);
        }
    }
    wf_si_set_mp_data();
}

void WFS_End(void)
{
    WFSWork* work = &g_wfs_work;
    OSIntrMode saved0 = OS_DisableInterrupts();

    if (g_wfs_initialized != 0) {
        void* table = work->table;

        if (table != 0) {
            wf_si_free(table);
            work->table = 0;
            work->table_size = 0;
        }

        work->state = 0;

        if (g_wfs_work.m_is_parent == 0) {
            FSFile* p = work->target_file;
            WFSChildContext* child = &work->context.child;
            if (p != 0) {
                FSArchive* arc = p->arc;
                work->target_file = 0;
                FS_NotifyArchiveAsyncEnd(arc, FS_RESULT_ERROR);
            }
            wf_si_free(child->recv_pkt_bmp_buf);
        } else {
            wf_si_end_task_thread();
        }

        WBT_End();
        g_wfs_initialized = 0;
    }

    OS_RestoreInterrupts(saved0);
}

int WFS_GetStatus(void)
{
    return g_wfs_work.state;
}

int WFS_GetCurrentBitmap(void)
{
    return g_wfs_work.context.parent.all_bitmap;
}

void WFS_EnableSync(u32 val_value)
{
    OSIntrMode saved = OS_DisableInterrupts();
    g_wfs_work.context.parent.sync_bitmap = val_value & ~1u;
    OS_RestoreInterrupts(saved);
}

void link_allocate_buffers(unsigned short arg)
{
    g_link_buffer_mode = arg;
    g_wireless_status = WIRELESS_IDLE;
    g_wireless_aid = 0;
    g_wireless_entry_open = 1;
    g_wm_system_buffer = Memory::allocate(LINK_WM_SYSTEM_BUF_SIZE, LINK_ALLOC_ALIGN);
    g_wireless_parent_param = (WMParentParam*)Memory::allocate(sizeof(WMParentParam), LINK_ALLOC_ALIGN);
    g_link_unused_buffer = Memory::allocate(LINK_UNUSED_BUFFER_SIZE, LINK_ALLOC_ALIGN);
    g_parent_bss_desc = (WMBssDesc*)Memory::allocate(sizeof(WMBssDesc), LINK_ALLOC_ALIGN);
    if (MB_IsMultiBootChild()) {
        MB_ReadMultiBootParentBssDesc(
                g_parent_bss_desc, LINK_MB_PARENT_MAX_SIZE, LINK_MB_CHILD_MAX_SIZE, 0, 1
        );
        g_link_channel = g_parent_bss_desc->channel;
        ++g_parent_bss_desc->gameInfo.tgid;
    }
    g_data_sharing_info = (WMDataSharingInfo*)Memory::allocate(sizeof(WMDataSharingInfo), LINK_ALLOC_ALIGN);
    g_data_sharing_set = (WMDataSet*)Memory::allocate(sizeof(WMDataSet), LINK_ALLOC_ALIGN);
    g_mp_send_buffer_size = LINK_MP_SEND_BUF_SIZE;
    g_mp_send_buffer = Memory::allocate(LINK_MP_SEND_BUF_SIZE, LINK_ALLOC_ALIGN);
    g_mp_recv_buffer_size = LINK_MP_RECV_BUF_SIZE;
    g_mp_recv_buffer = Memory::allocate(LINK_MP_RECV_BUF_SIZE, LINK_ALLOC_ALIGN);
    g_link_parent_param_template.channel = g_link_channel;
    WM_Init(g_wm_system_buffer, 1);
}

void wireless_start_as_parent(void)
{
    switch (g_wireless_status) {
        case WIRELESS_IDLE:
            g_wireless_status = WIRELESS_STARTING;
            g_wireless_target_mode = WIRELESS_PARENT;
            wireless_enable();
            break;
        case WIRELESS_STARTING:
            g_wireless_target_mode = WIRELESS_PARENT;
            break;
        case WIRELESS_CHILD:
            g_wireless_target_mode = WIRELESS_PARENT;
            wireless_reset();
            break;
        case WIRELESS_ERROR:
        case WIRELESS_PARENT:
            break;
    }
}

void wireless_start_as_child(void)
{
    switch (g_wireless_status) {
        case WIRELESS_IDLE:
            g_wireless_status = WIRELESS_STARTING;
            g_wireless_target_mode = WIRELESS_CHILD;
            wireless_enable();
            break;
        case WIRELESS_STARTING:
            g_wireless_target_mode = WIRELESS_CHILD;
            break;
        case WIRELESS_PARENT:
            g_wireless_target_mode = WIRELESS_CHILD;
            wireless_reset();
            break;
        case WIRELESS_ERROR:
        case WIRELESS_CHILD:
            break;
    }
}

void wireless_shutdown(void)
{
    switch (g_wireless_status) {
        case WIRELESS_IDLE:
            break;
        case WIRELESS_ERROR:
            break;
        case WIRELESS_STARTING:
            g_wireless_target_mode = WIRELESS_IDLE;
            break;
        case WIRELESS_PARENT:
        case WIRELESS_CHILD:
            g_wireless_target_mode = WIRELESS_IDLE;
            wireless_reset();
            break;
    }
}

int wireless_get_status(void)
{
    return g_wireless_status;
}

int wireless_get_aid(void)
{
    return g_wireless_aid;
}

int wireless_step_data_sharing(unsigned char* send_data, unsigned short* out)
{
    if (WM_StepDataSharing(g_data_sharing_info, send_data, g_data_sharing_set) != WM_ERRCODE_SUCCESS)
        return 0;
    *out = g_data_sharing_set->receivedBitmap;
    return 1;
}

void* wireless_get_shared_data(unsigned short aid)
{
    return WM_GetSharedDataAddress(g_data_sharing_info, g_data_sharing_set, aid);
}

void wireless_reload_parent_param(void)
{
    MI_CpuCopy32(&g_link_parent_param_template, g_wireless_parent_param, sizeof(WMParentParam));
    g_parent_tgid = g_parent_tgid + 1;
    g_wireless_parent_param->tgid = g_parent_tgid;
}

void wireless_on_set_entry(void* arg)
{ }

void wireless_on_enable(void* arg)
{
    WMCallback* cb = (WMCallback*)arg;

    if (cb->errcode == WM_ERRCODE_SUCCESS) {
        switch (g_wireless_target_mode) {
            case WIRELESS_IDLE:
                wireless_disable();
                return;
            case WIRELESS_PARENT:
            case WIRELESS_CHILD:
                wireless_power_on();
                return;
        }
        return;
    }
    g_wireless_status = WIRELESS_ERROR;
}

void wireless_on_disable(void* arg)
{
    WMCallback* cb = (WMCallback*)arg;

    if (cb->errcode == WM_ERRCODE_SUCCESS) {
        switch (g_wireless_target_mode) {
            case WIRELESS_IDLE:
                g_wireless_status = WIRELESS_IDLE;
                break;
            case WIRELESS_PARENT:
                g_wireless_status = WIRELESS_IDLE;
                wireless_start_as_parent();
                break;
            case WIRELESS_CHILD:
                g_wireless_status = WIRELESS_IDLE;
                wireless_start_as_child();
                break;
        }
    } else {
        g_wireless_status = WIRELESS_ERROR;
    }
}

void wireless_on_power_on(void* arg)
{
    WMCallback* cb = (WMCallback*)arg;

    if (cb->errcode == WM_ERRCODE_SUCCESS) {
        switch (g_wireless_target_mode) {
            case WIRELESS_IDLE:
                wireless_power_off();
                return;
            case WIRELESS_PARENT:
                if (wireless_set_indication_callback() == 0)
                    return;
                wireless_reload_parent_param();
                if (wireless_set_parent_parameter() != 0)
                    return;
                g_wireless_target_mode = WIRELESS_IDLE;
                wireless_reset();
                return;
            case WIRELESS_CHILD:
                if (wireless_set_indication_callback() != 1)
                    return;
                if (wireless_start_connect() != 0)
                    return;
                g_wireless_target_mode = WIRELESS_IDLE;
                wireless_reset();
                return;
        }
    } else {
        g_wireless_status = WIRELESS_ERROR;
    }
}

void wireless_on_power_off(void* arg)
{
    WMCallback* cb = (WMCallback*)arg;
    int s;

    if (cb->errcode == WM_ERRCODE_SUCCESS) {
        s = g_wireless_target_mode;
        switch (s) {
            case WIRELESS_IDLE:
                wireless_disable();
                break;
            case WIRELESS_PARENT:
            case WIRELESS_CHILD:
                wireless_power_on();
                break;
        }
        return;
    }
    g_wireless_status = WIRELESS_ERROR;
}

void wireless_on_indication(void* arg)
{ }

static EmptyInit s_empty_init;

void wireless_on_reset(void* arg)
{
    WMCallback* cb = (WMCallback*)arg;
    int x;

    if (cb->errcode == WM_ERRCODE_SUCCESS) {
        x = g_wireless_target_mode;
        g_wireless_aid = 0;
        switch (x) {
            case WIRELESS_IDLE:
                wireless_power_off();
                return;
            case WIRELESS_PARENT:
                wireless_reload_parent_param();
                if (wireless_set_parent_parameter() != 0)
                    return;
                g_wireless_target_mode = WIRELESS_IDLE;
                wireless_reset();
                return;
            case WIRELESS_CHILD:
                if (wireless_start_connect() != 0)
                    return;
                g_wireless_target_mode = WIRELESS_IDLE;
                wireless_reset();
                return;
        }
    } else {
        g_wireless_status = WIRELESS_ERROR;
    }
}

void wireless_on_set_parent_parameter(void* arg)
{
    WMCallback* cb = (WMCallback*)arg;

    if (cb->errcode == WM_ERRCODE_SUCCESS) {
        switch (g_wireless_target_mode) {
            case WIRELESS_IDLE:
                wireless_reset();
                break;
            case WIRELESS_PARENT:
                if (wireless_start_parent() != 0) {
                    return;
                }
                g_wireless_target_mode = WIRELESS_IDLE;
                wireless_reset();
                break;
            case WIRELESS_CHILD:
                g_wireless_target_mode = WIRELESS_CHILD;
                wireless_reset();
                break;
        }
    } else {
        g_wireless_target_mode = WIRELESS_IDLE;
        wireless_reset();
    }
}

void wireless_on_start_parent(void* arg)
{
    WmParentStartedArg* cb = (WmParentStartedArg*)arg;
    int v;

    if (cb->errcode == WM_ERRCODE_SUCCESS) {
        v = cb->state;
        switch (v) {
            case WM_STATECODE_PARENT_START: {
                int sel = g_wireless_target_mode;
                g_wireless_aid = 0;
                switch (sel) {
                    case 0:
                        wireless_reset();
                        break;
                    case WIRELESS_PARENT:
                        if (wireless_start_mp() != 0)
                            return;
                        g_wireless_target_mode = WIRELESS_IDLE;
                        wireless_reset();
                        break;
                    case WIRELESS_CHILD:
                        g_wireless_target_mode = WIRELESS_CHILD;
                        wireless_reset();
                        break;
                }
                break;
            }
            case WM_STATECODE_BEACON_SENT:
                break;
            case WM_STATECODE_CONNECTED: {
                u16 buf[3];
                int matched;
                int cnt_value;
                u8* flag_p;
                u16* item_p;

                matched = 0;
                MI_CpuCopy8(cb->macAddress, buf, LINK_MAC_SIZE);

                flag_p = g_download_play_child_accepted_from_aid1;
                item_p = g_download_play_mac_addresses_from_aid1[0];
                cnt_value = 1;
                do {
                    if (*flag_p != 0) {
                        if (mac_address_equals(buf, item_p) != 0) {
                            u16 idx = cb->aid;
                            MI_CpuCopy8(buf, g_player_mac_addresses[idx], LINK_MAC_SIZE);
                            matched = 1;
                            break;
                        }
                    }
                    cnt_value++;
                    flag_p++;
                    item_p += 3;
                } while (cnt_value < LINK_MAX_PLAYERS);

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
        g_wireless_target_mode = WIRELESS_IDLE;
        wireless_reset();
    }
}

void wireless_on_start_connect(void* arg)
{
    WmConnectStartedArg* p = (WmConnectStartedArg*)arg;
    int g;
    if (p->errcode == WM_ERRCODE_SUCCESS) {
        g = g_wireless_target_mode;
        switch (g) {
            case 0:
            case WIRELESS_PARENT:
                wireless_reset();
                return;
            case WIRELESS_CHILD:
                switch (p->state) {
                    case WM_STATECODE_CONNECTED:
                        g_wireless_aid = p->aid;
                        if (g_wireless_status == WIRELESS_CHILD)
                            return;
                        if (wireless_start_mp() != 0)
                            return;
                        g_wireless_target_mode = WIRELESS_IDLE;
                        wireless_reset();
                        return;
                    case WM_STATECODE_DISCONNECTED:
                        g_wireless_target_mode = WIRELESS_IDLE;
                        if (g_wireless_status == WIRELESS_STARTING)
                            return;
                        wireless_reset();
                        return;
                    case WM_STATECODE_CONNECT_START:
                    case WM_STATECODE_BEACON_LOST:
                        break;
                    default:
                        g_wireless_target_mode = WIRELESS_IDLE;
                        wireless_reset();
                        return;
                }
                break;
            default:
                return;
        }
    } else {
        g_wireless_target_mode = WIRELESS_IDLE;
        wireless_reset();
    }
}

void wireless_on_start_mp(void* arg)
{
    WMStartMPCallback* cb = (WMStartMPCallback*)arg;
    unsigned short errcode = cb->errcode;
    if (errcode == WM_ERRCODE_SUCCESS) {
        switch (cb->state) {
            case WM_STATECODE_MP_START:
                switch (g_wireless_target_mode) {
                    case WIRELESS_IDLE:
                        wireless_reset();
                        return;
                    case WIRELESS_PARENT:
                    case WIRELESS_CHILD:
                        if (wireless_start_data_sharing() == 0) {
                            g_wireless_target_mode = WIRELESS_IDLE;
                            wireless_reset();
                        } else {
                            g_wireless_status = g_wireless_target_mode;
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
                g_wireless_target_mode = WIRELESS_IDLE;
                wireless_reset();
                return;
        }
    }
}

int wireless_set_entry(void)
{
    if (WMi_SetMPParentFlag(wireless_on_set_entry, g_wireless_entry_open) != WM_ERRCODE_OPERATING) {
        g_wireless_status = WIRELESS_ERROR;
        return 0;
    }
    return 1;
}

int wireless_enable(void)
{
    if (WM_Enable(wireless_on_enable) != WM_ERRCODE_OPERATING) {
        g_wireless_status = WIRELESS_ERROR;
        return 0;
    }
    return 1;
}

int wireless_disable(void)
{
    if (WM_Disable(wireless_on_disable) != WM_ERRCODE_OPERATING) {
        g_wireless_status = WIRELESS_ERROR;
        return 0;
    }
    return 1;
}

int wireless_power_on(void)
{
    if (WM_PowerOn(wireless_on_power_on) != WM_ERRCODE_OPERATING) {
        g_wireless_status = WIRELESS_ERROR;
        return 0;
    }
    return 1;
}

int wireless_power_off(void)
{
    if (WM_PowerOff(wireless_on_power_off) != WM_ERRCODE_OPERATING) {
        g_wireless_status = WIRELESS_ERROR;
        return 0;
    }
    return 1;
}

int wireless_set_indication_callback(void)
{
    if (WM_SetIndCallback(wireless_on_indication) != WM_ERRCODE_SUCCESS) {
        g_wireless_status = WIRELESS_ERROR;
        return 0;
    }
    return 1;
}

int wireless_reset(void)
{
    int r = WM_Reset(wireless_on_reset);
    WFS_End();
    if (r != WM_ERRCODE_OPERATING) {
        g_wireless_status = WIRELESS_ERROR;
        return 0;
    }
    return 1;
}

int wireless_set_parent_parameter(void)
{
    return WM_SetParentParameter(wireless_on_set_parent_parameter, g_wireless_parent_param)
            == WM_ERRCODE_OPERATING;
}

int wireless_start_parent(void)
{
    return WM_StartParent(wireless_on_start_parent) == WM_ERRCODE_OPERATING;
}

int wireless_start_connect(void)
{
    return WM_StartConnect(wireless_on_start_connect, g_parent_bss_desc, 0) == WM_ERRCODE_OPERATING;
}

int wireless_start_mp(void)
{
    unsigned short flag = (unsigned short)(g_wireless_parent_param->CS_Flag == 0 ? 1 : 0);
    unsigned short s0 = (unsigned short)g_mp_send_buffer_size;

    int r = WM_StartMPEx(
            wireless_on_start_mp,
            (u16*)g_mp_recv_buffer,
            (unsigned short)g_mp_recv_buffer_size,
            (u16*)g_mp_send_buffer,
            s0,
            flag,
            0,
            0,
            0,
            0,
            1
    );

    if (r == WM_ERRCODE_OPERATING) {
    } else {
        return 0;
    }
    return 1;
}

int wireless_start_data_sharing(void)
{
    int flag = (g_link_buffer_mode <= 1) ? 1 : 0;
    if (WM_StartDataSharing(
                g_data_sharing_info,
                LINK_DATA_SHARING_PORT,
                LINK_AID_BITMAP_ALL,
                LINK_DATA_SHARING_LENGTH,
                flag
        )
        != WM_ERRCODE_SUCCESS)
        return 0;
    return 1;
}

void channel_measure_start(void* sys_buf, ChannelMeasureCallback callback)
{
    g_channel_measure_callback = callback;
    if (g_channel_measure_state != LINK_CM_STATE_IDLE) {
        channel_measure_report(-LINK_CM_ERR_BUSY);
        return;
    }
    if (WM_Initialize(sys_buf, channel_measure_wm_callback, 1) != WM_ERRCODE_OPERATING) {
        channel_measure_report(-1);
        return;
    }
    channel_measure_set_state(0);
}

void channel_measure_wm_callback(void* arg)
{
    WMCallback* cb = (WMCallback*)arg;

    switch (cb->apiid) {
        case WM_APIID_INITIALIZE:
            if (cb->errcode != WM_ERRCODE_SUCCESS)
                channel_measure_report(-LINK_CM_ERR_INIT_FAILED);
            else
                channel_measure_begin();
            break;
        case WM_APIID_MEASURE_CHANNEL:
            ((WMMeasureChannelCallback*)arg)->OnChannelMeasured();
            break;
        case WM_APIID_END:
            channel_measure_set_state(LINK_CM_STATE_IDLE);
            channel_measure_report(g_channel_measure_outcome);
            g_channel_measure_callback = 0;
            break;
        default:
            channel_measure_report(g_channel_measure_outcome);
            break;
    }
}

void channel_measure_begin(void)
{
    int r;
    g_channel_measure_outcome = 0;
    g_channel_measure_best_ratio = LINK_CM_BUSY_RATIO_START;
    r = channel_measure_measure_next(1);
    if (r == 1) {
        channel_measure_finish(-LINK_CM_ERR_NO_CHANNEL);
    } else if (r == LINK_CM_NEXT_REFUSED) {
        channel_measure_finish(-LINK_CM_ERR_REFUSED);
    } else {
        channel_measure_set_state(1);
    }
}

int channel_measure_measure_next(u16 channel)
{
    u16 num_items = channel;
    u16 mask = WM_GetAllowedChannel();
    while (((1 << (num_items - 1)) & mask) == 0) {
        num_items++;
        if (num_items > LINK_MAX_CHANNEL)
            return 1;
    }
    if (WM_MeasureChannel(
                channel_measure_wm_callback,
                LINK_MEASURE_CCA_MODE,
                LINK_MEASURE_ED_THRESHOLD,
                num_items,
                LINK_MEASURE_TIME
        )
        != WM_ERRCODE_OPERATING)
        return LINK_CM_NEXT_REFUSED;
    return 0;
}

void WMMeasureChannelCallback::OnChannelMeasured()
{
    u16 a, current, v;
    int r;
    if (this->errcode != WM_ERRCODE_SUCCESS) {
        channel_measure_finish(-LINK_CM_ERR_MEASURE);
        return;
    }
    a = this->ccaBusyRatio;
    current = g_channel_measure_best_ratio;
    v = this->channel;
    if (a < current) {
        g_channel_measure_best_ratio = a;
        g_channel_measure_candidate_count = 1;
        g_channel_measure_candidates[0] = v;
    } else if (a == current) {
        g_channel_measure_candidates[g_channel_measure_candidate_count] = v;
        g_channel_measure_candidate_count++;
    }
    r = channel_measure_measure_next((u16)(v + 1));
    if (r == 1) {
        int num_items = OS_GetTickLo();
        int idx = num_items % g_channel_measure_candidate_count;
        g_channel_measure_outcome = g_channel_measure_candidates[idx];
        channel_measure_finish(g_channel_measure_outcome);
    } else if (r == LINK_CM_NEXT_REFUSED) {
        channel_measure_finish(-LINK_CM_ERR_REFUSED);
    }
}

void channel_measure_finish(short v)
{
    g_channel_measure_outcome = v;
    channel_measure_end_wm();
    channel_measure_set_state(LINK_CM_STATE_ENDING);
}

void channel_measure_end_wm(void)
{
    if (WM_End(channel_measure_wm_callback) == WM_ERRCODE_OPERATING)
        return;
    OS_Terminate();
}

void channel_measure_set_state(int v)
{
    g_channel_measure_state = v;
}

void channel_measure_report(int x)
{
    ChannelLevelReply reply;
    ChannelMeasureCallback fn = g_channel_measure_callback;
    if (fn == 0)
        return;
    if (x > 0) {
        reply.result = 0;
        reply.channel = (u16)x;
    } else {
        reply.result = (s16)x;
        reply.channel = 0;
    }
    fn(&reply);
}

void link_on_wfs_state_changed(int state)
{
    WFS_GetStatus();
}

void* link_allocate_or_free(void* arg, unsigned int size, void* ptr)
{
    if (ptr == 0)
        return Memory::allocate(size, LINK_ALLOC_ALIGN);
    Memory::deallocate(ptr);
    return 0;
}

void link_step_wireless(void)
{
    s32 timeout_ticks;
    s32 synced_count;
    u16(*mac)[3];
    s32 slot;
    MBUserInfo* user;
    u16 send_status;
    InputLogRecord* end_rec;
    InputLogRecord* in_rec;
    u16(*peer_mac)[3];
    InputLogRecord* frame_rec;
    s32 frame_idx;
    s32 all_ready;
    InputLogRecord* any_rec;
    MBUserInfo* info;
    s32 end_idx;
    InputLogRecord* ver_rec;
    s32 any_idx;
    s32 all_end;
    s32 peer;
    s32 in_idx;
    InputLogRecord* own;
    s32 ver_idx;
    s32 aid;
    s32 all_in;
    u8* host_pkt;
    u8* pkt;
    u8 chunk;
    s32 any_in;
    InputLogRecord* rdy_rec;
    u32 peers;
    s32 rdy_idx;

    if (g_link_needs_buffers != 0) {
        link_allocate_buffers(2);
        g_link_needs_buffers = 0;
    }
    synced_count = 0;
    timeout_ticks = g_link_initialized != 0 ? LINK_STEP_TIMEOUT : LINK_START_TIMEOUT;
    g_link_status_flags |= LINK_STATUS_BUSY;
    g_link_status_flags &= (u16)~LINK_STATUS_CHANNEL_MASK;
    g_link_status_flags |= (g_link_channel << 8) & LINK_STATUS_CHANNEL_MASK;
    while (!synced_count && timeout_ticks != 0) {
        if (g_profile_exchange_countdown != 0) {
            if (g_link_status_flags & LINK_STATUS_RECEIVED) {
                g_profile_exchange_countdown--;
            }
            if (g_profile_exchange_countdown != 0) {
                if (g_profile_exchange_countdown > LINK_MAX_PLAYERS) {
                    chunk = LINK_MAX_PLAYERS - 1;
                } else {
                    chunk = g_profile_exchange_countdown - 1;
                }
                g_local_input_record.flags |= INPUT_RECORD_WAITING;
                MI_CpuCopy8(&g_local_input_record.flags, g_link_send_packet, sizeof(u16));
                MI_CpuCopy8(&chunk, &g_link_send_packet[0x2], 1);
                MI_CpuCopy8(
                        &g_player_profiles[chunk], &g_link_send_packet[LINK_PKT_PROFILE], LINK_PROFILE_SIZE
                );
            } else {
                g_local_input_record.flags &= (u16)~INPUT_RECORD_WAITING;
            }
        }
        if (g_profile_exchange_countdown == 0) {
            MI_CpuCopy8(&g_local_input_record.flags, g_link_send_packet, sizeof(u16));
            MI_CpuCopy8(&g_local_input_record.frame, &g_link_send_packet[LINK_PKT_FRAME], sizeof(u32));
            MI_CpuCopy8(&g_local_input_record.keys, &g_link_send_packet[LINK_PKT_KEYS], sizeof(u16));
            MI_CpuCopy8(&g_local_input_record.touch.x, &g_link_send_packet[LINK_PKT_TOUCH_X], 1);
            MI_CpuCopy8(&g_local_input_record.touch.y, &g_link_send_packet[LINK_PKT_TOUCH_Y], 1);
            MI_CpuCopy8(&g_local_input_record.touch.touch, &g_link_send_packet[LINK_PKT_TOUCH_DOWN], 1);
            MI_CpuCopy8(
                    &g_local_input_record.input_yaw, &g_link_send_packet[LINK_PKT_INPUT_YAW], sizeof(u16)
            );
            MI_CpuCopy8(&g_link_posted_player_count, &g_link_send_packet[LINK_PKT_PLAYER_COUNT], 1);
            MI_CpuCopy8(&g_owner_language, &g_link_send_packet[LINK_PKT_LANGUAGE], 1);
            MI_CpuCopy8(
                    g_local_input_record.settings, &g_link_send_packet[LINK_PKT_SETTINGS], LINK_SETTINGS_SIZE
            );
        }
        g_link_status_flags &= (u16)~LINK_STATUS_RECEIVED;
        switch (wireless_get_status()) {
            case WIRELESS_IDLE:
                if (g_link_mode == LINK_MODE_PARENT) {
                    wireless_start_as_parent();
                    WFS_Init(1, 1, &link_on_wfs_state_changed, &link_allocate_or_free, 0);
                } else if (g_link_mode == LINK_MODE_CHILD) {
                    wireless_start_as_child();
                    WFS_Init(0, 1, &link_on_wfs_state_changed, &link_allocate_or_free, 0);
                }
                synced_count = 0;
                break;
            case WIRELESS_ERROR:
                synced_count = 0;
                break;
            case WIRELESS_STARTING:
                synced_count = 0;
                break;
            case WIRELESS_PARENT:
                synced_count = wireless_step_data_sharing(g_link_send_packet, &send_status);
                if (synced_count != 0) {
                    g_link_status_flags |= LINK_STATUS_RECEIVED | LINK_STATUS_SHARING;
                }
                if (g_player_input_records[0].flags & INPUT_RECORD_LOAD_SIGNAL) {
                    synced_count = 1;
                }
                break;
            case WIRELESS_CHILD:
                if ((g_local_input_record.flags & INPUT_RECORD_LOAD_REQUEST)
                    && (g_player_input_records[0].flags & INPUT_RECORD_LOAD_SIGNAL)) {
                    synced_count = 1;
                } else {
                    synced_count = wireless_step_data_sharing(g_link_send_packet, &send_status);
                    if (synced_count != 0) {
                        g_link_status_flags |= LINK_STATUS_RECEIVED | LINK_STATUS_SHARING;
                    }
                    if (g_local_input_record.flags & INPUT_RECORD_LOAD_REQUEST) {
                        synced_count = 1;
                    }
                }
                break;
            default:
                synced_count = 0;
                break;
        }
        if (g_link_status_flags & LINK_STATUS_RECEIVED) {
            g_link_local_player_id = wireless_get_aid();
            g_link_present_player_count = 0;
            timeout_ticks = LINK_STEP_TIMEOUT;
            host_pkt = (u8*)wireless_get_shared_data(0);
            if (host_pkt != 0) {
                MI_CpuCopy8(host_pkt, &g_player_input_records[0].flags, sizeof(u16));
                if (g_player_input_records[0].flags & INPUT_RECORD_PRESENT) {
                    if (g_player_input_records[0].flags & INPUT_RECORD_WAITING) {
                        if (g_link_local_player_id != 0) {
                            MI_CpuCopy8(host_pkt + LINK_PKT_PROFILE_INDEX, &chunk, 1);
                            switch (chunk) {
                                default:
                                    break;
                                case 0:
                                    g_local_input_record.flags &= (u16)~INPUT_RECORD_WAITING;
                                    MI_CpuClear8(&g_player_profiles[0], LINK_PROFILE_SIZE);
                                    MI_CpuCopy8(
                                            host_pkt + LINK_PKT_PROFILE,
                                            &g_player_profiles[0],
                                            LINK_PROFILE_SIZE
                                    );
                                    break;
                                case 1:
                                    MI_CpuClear8(&g_player_profiles[1], LINK_PROFILE_SIZE);
                                    MI_CpuCopy8(
                                            host_pkt + LINK_PKT_PROFILE,
                                            &g_player_profiles[1],
                                            LINK_PROFILE_SIZE
                                    );
                                    break;
                                case 2:
                                    MI_CpuClear8(&g_player_profiles[2], LINK_PROFILE_SIZE);
                                    MI_CpuCopy8(
                                            host_pkt + LINK_PKT_PROFILE,
                                            &g_player_profiles[2],
                                            LINK_PROFILE_SIZE
                                    );
                                    break;
                                case 3:
                                    MI_CpuClear8(&g_player_profiles[3], LINK_PROFILE_SIZE);
                                    MI_CpuCopy8(
                                            host_pkt + LINK_PKT_PROFILE,
                                            &g_player_profiles[3],
                                            LINK_PROFILE_SIZE
                                    );
                                    break;
                            }
                        }
                        synced_count = 0;
                    } else {
                        for (aid = 0; aid < LINK_MAX_PLAYERS; aid++) {
                            pkt = (u8*)wireless_get_shared_data(aid);
                            MI_CpuClear8(&g_player_input_records[aid], sizeof(InputLogRecord));
                            if (pkt != 0) {
                                MI_CpuCopy8(pkt, &g_player_input_records[aid].flags, sizeof(u16));
                                if (g_player_input_records[aid].flags & INPUT_RECORD_PRESENT) {
                                    g_link_present_player_count++;
                                    MI_CpuCopy8(
                                            pkt + LINK_PKT_FRAME,
                                            &g_player_input_records[aid].frame,
                                            sizeof(u32)
                                    );
                                    MI_CpuCopy8(
                                            pkt + LINK_PKT_KEYS,
                                            &g_player_input_records[aid].keys,
                                            sizeof(u16)
                                    );
                                    MI_CpuCopy8(
                                            pkt + LINK_PKT_TOUCH_X, &g_player_input_records[aid].touch.x, 1
                                    );
                                    MI_CpuCopy8(
                                            pkt + LINK_PKT_TOUCH_Y, &g_player_input_records[aid].touch.y, 1
                                    );
                                    MI_CpuCopy8(
                                            pkt + LINK_PKT_TOUCH_DOWN,
                                            &g_player_input_records[aid].touch.touch,
                                            1
                                    );
                                    MI_CpuCopy8(
                                            pkt + LINK_PKT_INPUT_YAW,
                                            &g_player_input_records[aid].input_yaw,
                                            sizeof(u16)
                                    );
                                    MI_CpuCopy8(
                                            pkt + LINK_PKT_SETTINGS,
                                            g_player_input_records[aid].settings,
                                            LINK_SETTINGS_SIZE
                                    );
                                    if ((g_link_local_player_id != 0) && (aid == 0)) {
                                        MI_CpuCopy8(
                                                pkt + LINK_PKT_PLAYER_COUNT, &g_link_posted_player_count, 1
                                        );
                                        MI_CpuCopy8(pkt + LINK_PKT_LANGUAGE, &g_owner_language, 1);
                                    }
                                }
                            }
                        }
                        if (g_player_input_records[g_link_local_player_id].flags & INPUT_RECORD_PRESENT) {
                            if (g_link_local_player_id == 0) {
                                if (g_profile_exchange_countdown == 0) {
                                    peers = g_link_present_player_count;
                                    if (peers > 1) {
                                        all_ready = 1;
                                        for (rdy_rec = &g_player_input_records[1], rdy_idx = 1;
                                             rdy_idx < LINK_MAX_PLAYERS;
                                             rdy_rec++, rdy_idx++) {
                                            if ((rdy_rec->flags & INPUT_RECORD_PRESENT)
                                                && !(rdy_rec->flags & INPUT_RECORD_WAITING)) {
                                                all_ready = 0;
                                                break;
                                            }
                                        }
                                        if ((all_ready != 0) && (peers > 1)) {
                                            g_profile_exchange_countdown = LINK_PROFILE_EXCHANGE_STEPS;
                                            for (slot = 1,
                                                mac = &g_player_mac_addresses[1],
                                                user = &g_player_profiles[1];
                                                 slot < LINK_MAX_PLAYERS;
                                                 mac++, user++, slot++) {
                                                if (mac_address_is_zero(*mac) == 0) {
                                                    for (peer_mac = g_download_play_mac_addresses_from_aid1,
                                                        info = &g_download_play_profiles[1],
                                                        peer = 1;
                                                         peer < LINK_MAX_PLAYERS;
                                                         peer_mac++, info++, peer++) {
                                                        if (mac_address_equals(*mac, *peer_mac) != 0) {
                                                            MI_CpuCopy8(info, user, LINK_PROFILE_SIZE);
                                                        }
                                                    }
                                                }
                                            }
                                        }
                                    }
                                }
                                if (g_link_present_player_count > 1) {
                                    all_in = 1;
                                    for (in_rec = &g_player_input_records[1], in_idx = 1;
                                         in_idx < LINK_MAX_PLAYERS;
                                         in_rec++, in_idx++) {
                                        if ((in_rec->flags & INPUT_RECORD_PRESENT)
                                            && !(in_rec->flags & INPUT_RECORD_LOAD_REQUEST)) {
                                            all_in = 0;
                                            break;
                                        }
                                    }
                                    if ((all_in != 0)
                                        && !(g_player_input_records[0].flags & INPUT_RECORD_LOAD_SIGNAL)
                                        && !(g_local_input_record.flags & INPUT_RECORD_LOAD_SIGNAL)) {
                                        if (g_link_present_player_count > 2) {
                                            WFS_EnableSync(WFS_GetCurrentBitmap());
                                        }
                                        g_wireless_entry_open = 0;
                                        while (wireless_set_entry() != 1) {
                                        }
                                        g_local_input_record.flags |= INPUT_RECORD_LOAD_SIGNAL;
                                    }
                                    any_in = 0;
                                    for (any_rec = &g_player_input_records[1], any_idx = 1;
                                         any_idx < LINK_MAX_PLAYERS;
                                         any_rec++, any_idx++) {
                                        if ((any_rec->flags & INPUT_RECORD_PRESENT)
                                            && (any_rec->flags & INPUT_RECORD_LOAD_REQUEST)) {
                                            any_in = 1;
                                            break;
                                        }
                                    }
                                    if ((any_in == 0)
                                        && (g_player_input_records[0].flags & INPUT_RECORD_LOAD_SIGNAL)
                                        && (g_local_input_record.flags & INPUT_RECORD_LOAD_SIGNAL)) {
                                        g_wireless_entry_open = 1;
                                        while (wireless_set_entry() != 1) {
                                        }
                                        g_local_input_record.flags &= (u16)~INPUT_RECORD_LOAD_SIGNAL;
                                    }
                                }
                            }
                            for (frame_rec = g_player_input_records, frame_idx = 0;
                                 frame_idx < LINK_MAX_PLAYERS;
                                 frame_rec++, frame_idx++) {
                                if ((frame_rec->flags & INPUT_RECORD_PRESENT)
                                    && (frame_rec->frame
                                        != g_player_input_records[g_link_local_player_id].frame)) {
                                    g_local_input_record.frame = g_player_input_records[0].frame;
                                    g_link_status_flags |= LINK_STATUS_FRAME_MISMATCH;
                                    if (g_link_resync_countdown == 0) {
                                        synced_count = 0;
                                    }
                                    break;
                                }
                            }
                        } else {
                            synced_count = 0;
                        }
                    }
                } else {
                    synced_count = 0;
                }
            } else {
                synced_count = 0;
            }
        }
        if (timeout_ticks != 0) {
            timeout_ticks--;
        }
        if (synced_count == 0) {
            wait_for_v_blank_veneer();
            if (g_link_status_flags & LINK_STATUS_RECEIVED) {
                wait_for_v_blank_veneer();
            }
        }
    }
    g_link_status_flags &= (u16)~LINK_STATUS_BUSY;
    if (timeout_ticks != 0) {
        own = &g_player_input_records[g_link_local_player_id];
        for (ver_idx = 0, ver_rec = g_player_input_records; ver_idx < LINK_MAX_PLAYERS;
             ver_idx++, ver_rec++) {
            if (ver_rec->flags & INPUT_RECORD_PRESENT) {
                if (ver_rec->settings[LINK_BYTE_SYNC_POSITION] != own->settings[LINK_BYTE_SYNC_POSITION]) {
                    g_link_status_flags |= LINK_STATUS_POSITION_DESYNC;
                    break;
                } else if (ver_rec->settings[LINK_BYTE_SYNC_WINGS] != own->settings[LINK_BYTE_SYNC_WINGS]) {
                    g_link_status_flags |= LINK_STATUS_WINGS_DESYNC;
                    break;
                }
            }
        }
        if ((g_player_input_records[0].flags & INPUT_RECORD_LOAD_SIGNAL)
            || (g_local_input_record.flags & INPUT_RECORD_LOAD_REQUEST)) {
            g_link_resync_countdown = LINK_RESYNC_FRAMES;
        }
        if (g_link_resync_countdown != 0) {
            g_link_status_flags &= (u16) ~(LINK_STATUS_ERRORS | LINK_STATUS_FRAME_MISMATCH);
            g_local_input_record.settings[LINK_BYTE_SYNC_POSITION] = 0;
            g_local_input_record.settings[LINK_BYTE_SYNC_WINGS] = 0;
            g_link_handshake_passed = 0;
            g_local_input_record.flags &= (u16)~INPUT_RECORD_HANDSHAKE;
            g_link_resync_countdown--;
        }
        if (g_link_resync_countdown != 0) {
            return;
        }
        all_end = 1;
        for (end_idx = 0, end_rec = g_player_input_records; end_idx < LINK_MAX_PLAYERS;
             end_idx++, end_rec++) {
            if ((end_rec->flags & INPUT_RECORD_PRESENT) && !(end_rec->flags & INPUT_RECORD_HANDSHAKE)) {
                all_end = 0;
                break;
            }
        }
        if (!(g_local_input_record.flags & INPUT_RECORD_HANDSHAKE)) {
            return;
        }
        if (all_end == 0) {
            return;
        }
        g_local_input_record.flags &= (u16)~INPUT_RECORD_HANDSHAKE;
        g_link_handshake_passed = 1;
        return;
    }
    g_link_mode = LINK_MODE_LOCAL;
    g_link_status_flags |= LINK_STATUS_FAILED;
}

void link_on_parent_state_changed(u16 aid, u32 status, void* arg)
{
    switch (status) {
        case MB_COMM_PSTATE_NONE:
        case MB_COMM_PSTATE_INIT_COMPLETE:
            break;
        case MB_COMM_PSTATE_CONNECTED:
            if (aid >= LINK_MAX_PLAYERS)
                return;
            if (arg == 0)
                return;
            MI_CpuCopy8(
                    ((WmParentStartedArg*)arg)->macAddress,
                    g_download_play_mac_addresses[aid],
                    LINK_MAC_SIZE
            );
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
            g_download_play_wait_released = 1;
            break;
        case MB_COMM_PSTATE_ERROR:
        case MB_COMM_PSTATE_WAIT_TO_SEND:
            break;
    }
}

void link_on_channel_measured(ChannelLevelReply* reply)
{
    if (reply->result != 0)
        return;
    g_link_channel = reply->channel;
    g_channel_measure_done = 1;
}

void link_step_download_play_parent(void)
{
    if (g_download_play_stop_request != 0 && g_download_play_parent_step == LINK_DLP_STEP_COLLECT_PROFILES) {
        g_download_play_parent_step = LINK_DLP_STEP_SHUT_DOWN;
    }
    if (g_download_play_parent_step > LINK_DLP_STEP_COLLECT_PROFILES
        && g_download_play_parent_step < LINK_DLP_STEP_SHUT_DOWN
        && (g_link_posted_player_count != (u8)(MB_CommGetChildrenNumber() + 1)
            || (u32)MB_CommGetChildrenNumber() < 1)) {
        g_download_play_stop_request = 1;
        g_download_play_parent_step = LINK_DLP_STEP_SHUT_DOWN;
        g_link_status_flags |= LINK_STATUS_PLAYERS_CHANGED;
    }

    switch (g_download_play_parent_step) {
        case LINK_DLP_STEP_MEASURE_CHANNELS: {
            void* ptr = Memory::allocate(LINK_MB_WORK_SIZE, LINK_ALLOC_ALIGN);
            g_mb_work_buffer = ptr;
            g_channel_measure_done = 0;
            channel_measure_start(ptr, link_on_channel_measured);
            g_download_play_parent_step += 1;
            g_link_status_flags &= (u16)~LINK_STATUS_PLAYERS_CHANGED;
            break;
        }

        case LINK_DLP_STEP_WAIT_CHANNELS:
            if (g_channel_measure_done != 0) {
                g_download_play_parent_step += 1;
            }
            break;

        case LINK_DLP_STEP_START_PARENT: {
            void* p;
            int size;
            g_parent_tgid = (u16)OS_GetTickLo();
            MB_Init(g_mb_work_buffer,
                    g_download_play_profiles,
                    g_link_parent_param_template.ggid[0],
                    g_link_parent_param_template.ggid[1],
                    g_parent_tgid,
                    1);
            MB_SetParentCommParam(LINK_MB_PARENT_SIZE, LINK_MB_CHILD_SIZE, LINK_MB_MAX_CHILDREN);
            MB_CommSetParentStateCallback(link_on_parent_state_changed);
            MB_StartParent(g_link_channel);
            size = MB_GetSegmentLength(0);
            p = Memory::allocate(size, LINK_ALLOC_ALIGN);
            g_mb_segment_buffer = p;
            if (MB_ReadSegment(0, p, size) != 0) {
                MB_RegisterFile(&g_link_game_registry, g_mb_segment_buffer);
            }
            g_download_play_wait_released = 0;
            g_download_play_parent_step += 1;
            break;
        }

        case LINK_DLP_STEP_COLLECT_PROFILES: {
            int cnt2;
            int i2;
            u8* p9;
            MBUserInfo* profile;
            const MBUserInfo* found;
            u8* p_idx;
            MBUserInfo* child_profile;
            int idx;
            MBCommResponseRequestType sel1;
            int one_val;

            cnt2 = 1;
            i2 = cnt2;
            p9 = g_download_play_child_accepted_from_aid1;
            profile = &g_download_play_profiles[1];

            g_link_status_flags |= 0x9000;
            g_link_posted_player_count = cnt2;
            do {
                *p9 = 0;
                MI_CpuClear8(profile, LINK_PROFILE_SIZE);
                i2 += 1;
                p9 += 1;
                profile++;
            } while (i2 < LINK_MAX_PLAYERS);

            WM_ReadStatus(&g_wm_status);

            p_idx = g_download_play_child_accepted_from_aid1;
            child_profile = &g_download_play_profiles[1];
            idx = 1;
            sel1 = MB_COMM_RESPONSE_REQUEST_ACCEPT;
            one_val = idx;
            do {
                found = MB_CommGetChildUser(idx);
                if (found != 0 && ((g_wm_status.child_bitmap >> idx) & 1)) {
                    if (idx < LINK_MAX_PLAYERS) {
                        if (MB_CommGetParentState(idx) == MB_COMM_PSTATE_REQUESTED) {
                            MB_CommResponseRequest(idx, sel1);
                        } else if (MB_CommGetParentState(idx) == MB_COMM_PSTATE_WAIT_TO_SEND) {
                            cnt2 += 1;
                        }
                        *p_idx = one_val;
                        MI_CpuCopy8(found, child_profile, LINK_PROFILE_SIZE);
                        g_link_posted_player_count += 1;
                    } else if (MB_CommGetParentState(idx) == MB_COMM_PSTATE_REQUESTED) {
                        MB_CommResponseRequest(idx, MB_COMM_RESPONSE_REQUEST_KICK);
                    }
                }
                idx += 1;
                p_idx += 1;
                child_profile++;
            } while (idx < LINK_MB_AIDS_MAX + 1);

            if (g_download_play_wait_released != 0 && g_link_posted_player_count == cnt2) {
                if ((u32)g_link_posted_player_count > 1U) {
                    u8 inner;
                    u8 cnt_value;
                    int result;
                    MBCommResponseRequestType sel2;
                    cnt_value = 0;
                    inner = 1;
                    sel2 = MB_COMM_RESPONSE_REQUEST_DOWNLOAD;
                    do {
                        if (MB_CommResponseRequest(inner, sel2) == 1) {
                            cnt_value = (u8)(cnt_value + 1);
                        }
                        inner = (u8)(inner + 1);
                    } while ((u32)inner <= LINK_MB_AIDS_MAX);
                    result = cnt_value != 0;
                }
                g_download_play_parent_step += 1;
            }
            break;
        }

        case LINK_DLP_STEP_WAIT_ACCEPTED: {
            int ok = 1;
            u8* p = g_download_play_child_accepted_from_aid1;
            int k = 1;
            do {
                if (*p != 0 && MB_CommIsBootable(k) != 1) {
                    ok = 0;
                }
                k += 1;
                p += 1;
            } while (k < LINK_MAX_PLAYERS);
            if (ok != 0) {
                g_download_play_parent_step += 1;
                g_download_play_unused_step = 0;
                g_download_play_all_bootable = 1;
            }
            break;
        }

        case LINK_DLP_STEP_REQUEST_BOOT:
            if ((u32)g_link_posted_player_count > 1U) {
                int result;
                do {
                    u8 m;
                    u8 cnt_value;
                    cnt_value = 0;
                    m = 1;
                    do {
                        if (MB_CommResponseRequest(m, MB_COMM_RESPONSE_REQUEST_BOOT) == 1) {
                            cnt_value = (u8)(cnt_value + 1);
                        }
                        m = (u8)(m + 1);
                    } while ((u32)m <= LINK_MB_AIDS_MAX);
                    result = cnt_value != 0;
                } while (result == 0);
            }
            g_download_play_parent_step += 1;
            break;

        case LINK_DLP_STEP_SHUT_DOWN:
            g_download_play_wait_released = 0;
            g_link_status_flags &= 0x6FFF;
            MB_End();
            g_download_play_parent_step += 1;
            break;

        case LINK_DLP_STEP_WAIT_RELEASE:
            if (g_download_play_wait_released != 0) {
                g_download_play_parent_step += 1;
            }
            break;

        default:
            g_download_play_parent_step = 0;
            g_link_mode = LINK_MODE_LOCAL;
            Memory::deallocate(g_mb_work_buffer);
            Memory::deallocate(g_mb_segment_buffer);
            if (g_download_play_stop_request != 0) {
                u8* accepted = g_download_play_child_accepted_from_aid1;
                MBUserInfo* profile = &g_download_play_profiles[1];
                u16(*mac_address)[3] = g_download_play_mac_addresses_from_aid1;
                int start_len;
                g_download_play_stop_request = 0;
                g_link_posted_player_count = 0;
                start_len = 1;
                do {
                    *accepted = 0;
                    MI_CpuClear8(profile, LINK_PROFILE_SIZE);
                    MI_CpuClear8(mac_address, LINK_MAC_SIZE);
                    start_len += 1;
                    accepted += 1;
                    profile++;
                    mac_address += 1;
                } while (start_len < LINK_MAX_PLAYERS);
            }
            break;
    }

    {
        u8* src = (u8*)&g_local_input_record;
        u8* dst = (u8*)g_player_input_records;
        int index;

        g_link_status_flags &= (u16)~LINK_STATUS_CHANNEL_MASK;
        g_link_status_flags |= (g_link_channel << 8) & LINK_STATUS_CHANNEL_MASK;
        g_player_input_records[0].flags = g_player_input_records[1].flags = g_player_input_records[2].flags
                = g_player_input_records[3].flags = g_local_input_record.flags;
        g_player_input_records[0].keys = g_player_input_records[1].keys = g_player_input_records[2].keys
                = g_player_input_records[3].keys = g_local_input_record.keys;
        g_player_input_records[0].touch = g_player_input_records[1].touch = g_player_input_records[2].touch
                = g_player_input_records[3].touch = g_local_input_record.touch;
        g_player_input_records[0].input_yaw = g_player_input_records[1].input_yaw
                = g_player_input_records[2].input_yaw = g_player_input_records[3].input_yaw
                = g_local_input_record.input_yaw;
        for (index = 0; index < LINK_SETTINGS_SIZE; index++) {
            dst[LINK_RECORD_SETTINGS] = dst[LINK_RECORD_SETTINGS + LINK_RECORD_SIZE]
                    = dst[LINK_RECORD_SETTINGS + 2 * LINK_RECORD_SIZE]
                    = dst[LINK_RECORD_SETTINGS + 3 * LINK_RECORD_SIZE] = src[LINK_RECORD_SETTINGS];
            src++;
            dst++;
        }
    }
}

void link_step_local(void)
{
    int index;

    g_local_input_record.flags &= (u16)~INPUT_RECORD_PRESENT;
    g_player_input_records[0].flags = g_player_input_records[1].flags = g_player_input_records[2].flags
            = g_player_input_records[3].flags = g_local_input_record.flags;
    g_player_input_records[0].keys = g_player_input_records[1].keys = g_player_input_records[2].keys
            = g_player_input_records[3].keys = g_local_input_record.keys;
    g_player_input_records[0].touch = g_player_input_records[1].touch = g_player_input_records[2].touch
            = g_player_input_records[3].touch = g_local_input_record.touch;
    g_player_input_records[0].input_yaw = g_player_input_records[1].input_yaw
            = g_player_input_records[2].input_yaw = g_player_input_records[3].input_yaw
            = g_local_input_record.input_yaw;
    for (index = 0; index < LINK_SETTINGS_SIZE; index++) {
        g_player_input_records[0].settings[index] = g_player_input_records[1].settings[index]
                = g_player_input_records[2].settings[index] = g_player_input_records[3].settings[index]
                = g_local_input_record.settings[index];
    }
}

void link_step(void)
{
    TPData sample;
    u8 sel;

    g_local_input_record.keys = PAD_Read();

    read_touch_panel(&sample);

    g_local_input_record.touch.x = sample.x;
    g_local_input_record.touch.y = sample.y;
    g_local_input_record.touch.touch = sample.touch;
    g_local_input_record.touch.validity = sample.validity;
    g_local_input_record.flags |= INPUT_RECORD_PRESENT;

    sel = g_link_mode;
    switch (sel) {
        case 1:
            link_step_wireless();
            break;
        case LINK_MODE_CHILD:
            link_step_wireless();
            break;
        case LINK_MODE_DOWNLOAD_PLAY_PARENT:
            link_step_download_play_parent();
            break;
        default:
            g_link_mode = LINK_MODE_LOCAL;
        case 0:
            link_step_local();
            break;
    }

    g_local_input_record.frame += 1;

    if (g_link_mode == LINK_MODE_LOCAL) {
        switch (g_prev_link_mode) {
            default:
            case 0:
            case LINK_MODE_DOWNLOAD_PLAY_PARENT:
                break;
            case 1:
            case LINK_MODE_CHILD:
                g_link_status_flags &= (u16)~LINK_STATUS_SHARING;
                wireless_shutdown();
                g_link_present_player_count = 1;
                g_link_local_player_id = 0;
                break;
        }
    }

    g_prev_link_mode = g_link_mode;
}

typedef struct {
    u8 language;
    u8 favoriteColor;
    u8 birthday[2];
    u16 nick_name[10];
    u16 nick_name_length;
    u16 comment[26];
    u16 comment_length;
} OwnerInfo;

void link_init(void* parentParam, const void* game_registry)
{
    OwnerInfo buf;

    g_link_initialized = 0;
    MI_CpuCopy8(parentParam, &g_link_parent_param_template, sizeof(WMParentParam));
    MI_CpuCopy8(game_registry, &g_link_game_registry, sizeof(MBGameRegistry));
    MI_CpuClear8(&g_local_input_record, sizeof(g_local_input_record));
    MI_CpuClear8(g_download_play_mac_addresses, sizeof(g_download_play_mac_addresses));
    MI_CpuClear8(g_player_mac_addresses, sizeof(g_player_mac_addresses));
    MI_CpuClear8(g_download_play_profiles, sizeof(g_download_play_profiles));
    MI_CpuClear8(g_player_profiles, sizeof(g_player_profiles));
    MI_CpuClear8(g_player_input_records, sizeof(g_player_input_records));
    g_link_posted_player_count = 0;
    g_link_status_flags = 0;
    g_link_handshake_passed = 0;
    g_link_channel = 0;
    g_link_present_player_count = 1;
    g_link_local_player_id = 0;
    g_link_mode = LINK_MODE_LOCAL;
    if (MB_IsMultiBootChild()) {
        int count;

        g_link_mode = LINK_MODE_CHILD;
        count = LINK_START_TIMEOUT;
        while (!(WFS_GetStatus() == WFS_STATE_READY
                 && g_link_present_player_count == g_link_posted_player_count
                 && g_link_posted_player_count != 0)
               && count != 0) {
            g_link_status_flags |= LINK_STATUS_BUSY;
            wait_for_v_blank_veneer();
            link_step();
            count--;
        }
        if (count == 0) {
            g_link_status_flags |= LINK_STATUS_FAILED;
            wireless_shutdown();
            OS_SleepThread(0);
        }

        count = LINK_WAIT_TIMEOUT;
        g_local_input_record.flags |= INPUT_RECORD_WAITING;
        while ((g_local_input_record.flags & INPUT_RECORD_WAITING) && count != 0) {
            g_link_status_flags |= LINK_STATUS_BUSY;
            wait_for_v_blank_veneer();
            link_step();
            count--;
        }
        if (count == 0) {
            g_link_status_flags |= LINK_STATUS_FAILED;
            wireless_shutdown();
            OS_SleepThread(0);
        }

        link_clear_handshake_latch();
        count = LINK_WAIT_TIMEOUT;
        while (link_poll_handshake() == 0 && count != 0) {
            g_link_status_flags |= LINK_STATUS_BUSY;
            wait_for_v_blank_veneer();
            link_step();
            count--;
        }
        if (count == 0) {
            g_link_status_flags |= LINK_STATUS_FAILED;
            wireless_shutdown();
            OS_SleepThread(0);
        }

        link_raise_load_request();
        count = LINK_WAIT_TIMEOUT;
        while (link_is_load_signal_raised() == 0 && count != 0) {
            g_link_status_flags |= LINK_STATUS_BUSY;
            wait_for_v_blank_veneer();
            link_step();
            count--;
        }
        if (count == 0) {
            g_link_status_flags |= LINK_STATUS_FAILED;
            wireless_shutdown();
            OS_SleepThread(0);
        }
    } else {
        OS_GetOwnerInfo(&buf);
        MI_CpuClear8(&g_download_play_profiles[0], LINK_PROFILE_SIZE);
        g_download_play_profiles[0].favoriteColor = buf.favoriteColor;
        g_download_play_profiles[0].nameLength = buf.nick_name_length;
        g_player_profiles[0].favoriteColor = g_download_play_profiles[0].favoriteColor;
        g_download_play_profiles[0].player_no = 0;
        g_player_profiles[0].player_no = g_download_play_profiles[0].player_no;
        g_player_profiles[0].nameLength = g_download_play_profiles[0].nameLength;
        MI_CpuCopy8(buf.nick_name, g_download_play_profiles[0].name, buf.nick_name_length * 2);
        MI_CpuCopy8(buf.nick_name, g_player_profiles[0].name, buf.nick_name_length * 2);
        g_owner_language = buf.language;
        OS_GetMacAddress(g_download_play_mac_addresses[0]);
        OS_GetMacAddress(g_player_mac_addresses);
    }
    g_link_initialized = 1;
}

unsigned char get_link_byte(int player, int byte)
{
    return g_player_input_records[player].settings[byte];
}

void set_link_byte(int byte, int value)
{
    g_local_input_record.settings[byte] = value;
}

short get_angle_to_camera(int index)
{
    return g_player_input_records[index].input_yaw;
}

void link_set_player_input_yaw(int idx, unsigned short val_value)
{
    g_player_input_records[idx].input_yaw = val_value;
}

void link_set_local_input_yaw(int v)
{
    g_local_input_record.input_yaw = v;
}

unsigned short link_get_player_keys(int idx)
{
    return g_player_input_records[idx].keys;
}

u32 link_get_frame_counter(void)
{
    return g_local_input_record.frame;
}

TPData* link_get_player_touch(int idx)
{
    return &g_player_input_records[idx].touch;
}

int link_get_present_player_count(void)
{
    return g_link_present_player_count;
}

int get_local_player_id(void)
{
    return g_link_local_player_id;
}

unsigned short get_link_status(unsigned short mask)
{
    return g_link_status_flags & mask;
}

void clear_link_errors(void)
{
    g_link_status_flags &= (u16) ~(LINK_STATUS_ERRORS | LINK_STATUS_FRAME_MISMATCH);
    g_local_input_record.settings[LINK_BYTE_SYNC_POSITION] = 0;
    g_local_input_record.settings[LINK_BYTE_SYNC_WINGS] = 0;
}

int link_get_mode(void)
{
    return g_link_mode;
}

void link_set_mode(int v)
{
    g_link_mode = v;
}

int link_get_signal_level(void)
{
    if ((g_link_status_flags & LINK_STATUS_SHARING) == 0)
        return 0;
    return WM_GetLinkLevel();
}

int link_is_host(void)
{
    if (MB_IsMultiBootChild())
        return 0;
    return g_link_local_player_id == 0;
}

int link_is_not_host(void)
{
    if (MB_IsMultiBootChild())
        return 1;
    return g_link_local_player_id != 0;
}

int link_is_player_present(int index)
{
    return (g_player_input_records[index].flags & INPUT_RECORD_PRESENT) != 0;
}

void link_drop_load_request(void)
{
    g_local_input_record.flags &= (u16)~INPUT_RECORD_LOAD_REQUEST;
}

void link_raise_load_request(void)
{
    g_local_input_record.flags |= INPUT_RECORD_LOAD_REQUEST;
}

int link_is_load_signal_raised(void)
{
    return (g_player_input_records[0].flags & INPUT_RECORD_LOAD_SIGNAL) != 0;
}

void link_release_download_play_wait(void)
{
    g_download_play_wait_released = 1;
}

void link_request_download_play_stop(void)
{
    g_download_play_stop_request = 1;
}

MBUserInfo* link_get_player_profile(int idx)
{
    if (g_link_mode == LINK_MODE_DOWNLOAD_PLAY_PARENT)
        return &g_download_play_profiles[idx];
    return &g_player_profiles[idx];
}

int link_get_posted_player_count(void)
{
    return g_link_posted_player_count;
}

int get_owner_language(void)
{
    return g_owner_language;
}

void link_raise_handshake_flag(void)
{
    g_local_input_record.flags |= INPUT_RECORD_HANDSHAKE;
}

void link_clear_handshake_latch(void)
{
    g_link_handshake_passed = 0;
}

int link_poll_handshake(void)
{
    g_local_input_record.flags |= INPUT_RECORD_HANDSHAKE;
    if (g_link_handshake_passed != 0) {
        g_link_handshake_passed = 0;
        return 1;
    }
    return 0;
}

int link_check_file_result(int arg)
{
    if (arg != 0)
        return 1;
    g_link_status_flags |= LINK_STATUS_FILE_READ_FAILED;
    return MB_IsMultiBootChild() != 0;
}

int link_has_file_read_failed(void)
{
    return (g_link_status_flags & LINK_STATUS_FILE_READ_FAILED) != 0;
}
}
