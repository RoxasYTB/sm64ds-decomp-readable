#include "base_types.h"
#include "nitro/fs/fs_file_handle.h"
#include "nitro/fs/fs_archives.h"
#include "audio/sound_player.h"
#include "audio/sound_playback_record.h"
#include "nnsys/fnd/nns_foundation.h"
#include "engine/heap/heap_core.h"
#include "msl/msl_string.h"
#include "nitro/os/os_cache_ops.h"
#include "nnsys/snd/nns_sound_player.h"
#include "nitro/os/os_message_queue.h"
#include "nitro/os/os_threads.h"
#include "nitro/snd/snd_alarms.h"
#include "nitro/os/os_cpu_mode.h"
#include "nitro/mi/mi_memory_ops.h"

#define SND_ARC_ITEM_SEQ          0
#define SND_ARC_ITEM_BANK         1
#define SND_ARC_ITEM_WAVE_ARC     2
#define SND_ARC_ITEM_SEQ_ARC      3
#define SND_BANK_NUM_WAVE_ARCS    4
#define SND_WAVE_ARC_NONE         0xffff
#define SND_STREAM_FLAG_TIMER_ON  2
#define SND_DECIBEL_FLOOR         0x2d3
#define SND_NUM_PLAYERS           32
#define SND_NODE_LINK_OFFSET      0xc
#define SND_FOURCC_FATB           0x46415442
#define SND_FOURCC_FNTB           0x464e5442
#define SND_FOURCC_FIMG           0x46494d47

struct NNSSndPlayerHeap;
struct StreamCommand;
struct StreamPlayer;

typedef short s16;

typedef void (*SndHeapDisposeCallback)(void* mem, u32 size, u32 arc, u32 sound_file_id);
struct SndHeapBlock {
    NNSFndLink link;
    u32 size;
    SndHeapDisposeCallback callback;
    u32 arc;
    u32 sound_file_id;
    u8 pad18[8];
    u8 mem[1];
};

struct SndHeap {
    NNSFndHeapHandle frm_heap;
    NNSFndList levels;
};
typedef int s32;
typedef void (*FP)(void*, int, int*, int, int, int);
typedef signed char s8;

struct NitroFileHeader {
    u32 magic;
    u16 byte_order;
    u16 version;
    u32 file_size;
    u16 headerSize;
    u16 num_blocks;
};
struct NitroBlockHeader {
    u32 kind;
    u32 size;
};
struct NarcFileSpan {
    int start;
    int end;
};
struct NarcFatBlock {
    NitroBlockHeader header;
    u16 file_count;
    u16 reserved;
    NarcFileSpan files[1];
};

struct SeqArcEntry {
    int offset;
    u16 bank_id;
    u8 volume;
    u8 channel_priority;
    u8 player_priority;
    u8 player_number;
};

struct SeqFile {
    NitroFileHeader file_header;
    NitroBlockHeader block_header;
    int base_offset;
};

struct SeqArcFile {
    NitroFileHeader file_header;
    NitroBlockHeader block_header;
    int base_offset;
    int count;
    struct SeqArcEntry arr[1];
};
struct Entry {
    u8 kind;
    u8 b1;
    u8 b2;
    u8 b3;
    int w;
};
struct List {
    unsigned int count;
    struct Entry entries[1];
};

struct NNSSndArc {
    NitroFileHeader file_header;
    int symbol_offset;
    int symbol_size;
    int info_offset;
    int info_size;
    int file_table_offset;
    int file_table_size;
    int file_image_offset;
    int file_image_size;
    FSFile file;
    FSFileID sound_file_id;
    struct Hdr84* file_table;
    void* symbol_block;
    void* info;
};

struct SoundOffsetTable {
    unsigned count;
    int offset[1];
};
struct SndInfoBlock {
    NitroBlockHeader header;
    int seq_table;
    int seq_arc_table;
    int bank_table;
    int wave_arc_table;
    int player_table;
    int group_table;
};

struct SndArchiveInfo {
    u32 sound_file_id;
};

struct SndPlayerInfo {
    u8 seq_max;
    u8 pad1[3];
    u32 heap_size;
};

struct FatEntry {
    int offset;
    int size;
    void* address;
    int pad_c;
};
struct Hdr84 {
    NitroBlockHeader header;
    int count;
    struct FatEntry entries[1];
};
enum WaveFormat {
    WAVE_FORMAT_PCM8 = 0,
    WAVE_FORMAT_PCM16 = 1
};
enum CaptureFormat {
    CAPTURE_FORMAT_PCM16 = 0,
    CAPTURE_FORMAT_PCM8 = 1
};

struct CaptureStream {
    int active;
    int kind;
    int format;
    int buffer_l;
    int buffer_r;
    int buffer_size;
    int block_index;
    int channel_mask;
    int timer_channels;
    int capture_mask;
    int alarm;
    int num_blocks;
    void (*callback)(int, int, int, int, int);
    int callback_arg;
    NNSSndFader fade;
    int stop_after_fade;
    int volume;
};

struct CaptureMessage {
    struct CaptureStream* stream;
    int size, offset, buffer_l, buffer_r;
};
struct SoundStream {
    char pad0[8];
    int cb_arg0;
    int flags;
    int bufSize;
    int block_count;
    FP callback;
    int cb_arg1;
    int block_index;
    int volume;
    int alarm;
    int channel_mask;
    int chan_count;

    unsigned char chans[16];
    void advance_block(void*);
    void start_channel_timer();
};
struct StreamChannelInfo {
    int buffer_addr;
    int volume_offset;
};

struct ArchiveHandle {
    FSArchive arc;
    char* narc;
    NarcFatBlock* fat;
    unsigned char* file_image;
};
struct StreamCommand {
    char pad0[8];
    void* owner_8;
};

struct StreamPlayer : SoundStream {
    FSFile file;
    char pad1[0xc8 - 0x88];
    NNSSndFader fade;
    char pad1b[0xf0 - 0xd8];
    u32 flags;

    int stop_pending;
    int start_ready;
    char pad2[0x100 - 0xfc];
    int use_count;
    char pad3[0x114 - 0x104];
    int* owner_handle;
    char pad4[0x11c - 0x118];
    int volume_index;
    int last_volume;
    char pad5[0x12c - 0x124];
};

struct NNSSndPlayerHeap {
    NNSFndLink link;
    struct SndHeap* heap;
    NNSSndSeqPlayer* player;
    int player_index;
};

extern "C" {
extern int __aeabi_idiv(int a, int b);
extern const s16 SNDi_DecibelTable[];

#pragma cplusplus off
int s_sound_library_initialized;
unsigned int s_capture_lock;
unsigned int s_alarm_lock;
unsigned int s_channel_lock;
NNSFndList s_free_list;
NNSFndList s_prio_list;
struct SoundPlaybackRecord s_player[32];
NNSSndSeqPlayer s_seq_player[16];
#pragma cplusplus on
extern NNSFndList s_sound_stream_list;
extern int s_stream_block_addresses[];
extern struct StreamChannelInfo s_stream_channel_info[];
extern int s_capture_message_index;
extern int s_capture_thread_started;
extern OSMessageQueue s_capture_queue;
extern void* s_capture_queue_messages[];
extern struct CaptureStream s_capture_stream;
extern OSThread s_capture_thread;
extern struct CaptureMessage s_capture_messages[];
extern NNSSndArc* s_current;
extern NNSFndList s_free_command_list;
extern NNSFndList s_stream_command_list;
extern struct StreamPlayer s_stream_players[];
extern void SND_Init(void);
extern void SND_SetOutputSelector(s32 left, s32 right, s32 channel1, s32 channel3);
extern void SND_InvalidateWaveData(const void* start, const void* end);
extern void SND_InvalidateBankData(const void* start, const void* end);
extern void SND_InvalidateSeqData(const void* start, const void* end);
extern void SND_SetupChannelPcm(
        s32 chn,
        s32 wave_format,
        const void* data_addr,
        s32 loop_mode,
        s32 loop_start,
        s32 data_len,
        s32 volume,
        s32 chn_data_shift,
        s32 timer,
        s32 pan
);
extern void SND_SetChannelVolume(u32 chn_bit_mask, s32 volume, s32 chn_data_shift);
extern void SND_UnlockChannel(u32 chn_bit_mask, u32 flags);
extern void SND_LockChannel(u32 chn_bit_mask, u32 flags);
extern void SND_SetTrackMute(s32 player, u32 track_bit_mask, int flag);
extern void SND_SetupAlarm(s32 alarm, u32 tick, u32 period, SNDAlarmCallback cb, void* userData);
extern void
SND_SetupCapture(s32 capture, s32 format, void* bufferPtr, u32 length, int loop_flag, s32 in, s32 out);
extern void SND_StopTimer(u32 chn_bit_mask, u32 cap_bit_mask, u32 alarm_bit_mask, u32 flags);
extern void SND_StartTimer(u32 chn_bit_mask, u32 cap_bit_mask, u32 alarm_bit_mask, u32 flags);
extern void SND_SetTrackModSpeed(s32 player, u32 track_bit_mask, s32 speed);
extern void SND_SetTrackModDepth(s32 player, u32 track_bit_mask, s32 depth);
extern void SND_SetTrackPan(s32 player, u32 track_bit_mask, s32 pan);
extern void SND_SetTrackPitch(s32 player, u32 track_bit_mask, s32 pitch);
extern void SND_SetTrackVolume(s32 player, u32 track_bit_mask, s32 volume);
extern void SND_SetPlayerChannelPriority(s32 player, s32 prio);
extern void SND_SetPlayerVolume(s32 player, s32 volume);
extern void SND_SetPlayerTempoRatio(s32 player, s32 ratio);
extern void SND_PauseSeq(s32 player, int flag);
extern void SND_StopSeq(s32 player);
extern void SND_StartSeq(s32 player, const void* seq_base_ptr, u32 seq_offset, struct SNDBankData* bank_data);
extern int SND_IsFinishedCommandTag(u32 tag);
extern u32 SND_GetCurrentCommandTag(void);
extern void SND_WaitForCommandProc(u32 tag);
extern int SND_FlushCommand(u32 flags);
extern const struct SNDCommand* SND_RecvCommandReply(u32 flags);
extern u32 SND_GetPlayerStatus(void);
extern u16 SND_CalcChannelVolume(s32 x);
struct SNDWaveArc;
extern void SND_DestroyWaveArc(struct SNDWaveArc* wave_arc);
extern void SND_DestroyBank(struct SNDBankData* bank);
extern void SND_AssignWaveArc(struct SNDBankData* bank, int index, struct SNDWaveArc* wave_arc);

extern int NNS_FndOpenArchiveFileByIndex(FSFile* file, struct ArchiveHandle* archive, u32 idx);
extern int NNS_FndUnmountArchive(struct ArchiveHandle* self);
extern unsigned char* NNS_FndGetArchiveFileByIndex(struct ArchiveHandle* o, unsigned int i);
extern int NNS_FndMountArchive(struct ArchiveHandle* self, char* name, char* cursor);
extern int is_valid_archive_binary(void* cursor);
extern void sound_engine_end_sleep(void);
extern void begin_sleep(void);
extern void NNS_SndMain(void);
extern void NNS_SndInit(void);
extern int NNS_SndFreeAlarm(unsigned int bit);
extern int NNS_SndAllocAlarm(void);
extern void NNS_SndUnlockCapture(int bit_mask);
extern int NNS_SndLockCapture(unsigned int bit_mask);
extern void NNS_SndUnlockChannel(unsigned int bit_mask);
extern int NNS_SndLockChannel(unsigned int channel_mask);
extern void NNSi_SndInitResourceMgr(void);
extern void set_player_priority(NNSSndSeqPlayer* player, int prio);
extern void player_heap_dispose_callback(void* mem, u32 size, u32 arc, u32 sound_file_id);
extern void shutdown_player(NNSSndSeqPlayer* obj);
extern NNSSndSeqPlayer* alloc_seq_player(int prio);
extern void force_stop_seq(NNSSndSeqPlayer* player);
extern void insert_prio_list(NNSSndSeqPlayer* self);
extern void insert_player_list(NNSFndList* list, NNSSndSeqPlayer* player);
extern void init_player(NNSSndSeqPlayer* player);
extern struct SndHeap* NNSi_SndPlayerAllocHeap(int player_no, NNSSndSeqPlayer* player);
extern void NNSi_SndPlayerPause(NNSSndSeqPlayer* player, int flag);
extern void NNSi_SndPlayerStopSeq(NNSSndSeqPlayer* player, int fade_frames);
extern int NNSi_SndPlayerStartSeq(
        NNSSndSeqPlayer* player, const void* seq_data, u32 seq_offset, struct SNDBankData* bank
);
extern void NNSi_SndPlayerFreeSeqPlayer(NNSSndSeqPlayer* player);
extern NNSSndSeqPlayer* NNSi_SndPlayerAllocSeqPlayer(NNSSndHandle* handle, int player_idx, int prio);
extern void NNS_SndPlayerSetSeqArcNo(NNSSndHandle* handle, int seqArcNo, int index);
extern void NNS_SndPlayerSetSeqNo(NNSSndHandle* handle, int seqNo);
extern void NNS_SndHandleReleaseSeq(NNSSndHandle* handle);
extern void NNS_SndHandleInit(NNSSndHandle* handle);
extern void NNS_SndPlayerPauseByPlayerNo(int idx, int val);
extern void NNS_SndPlayerStopSeqByPlayerNo(int player_no, int fade_frames);
extern void NNS_SndPlayerStopSeq(NNSSndHandle* handle, int fade);
extern int NNS_SndPlayerCreateHeap(int player_no, struct SndHeap* heap, u32 size);
extern void NNSi_SndPlayerMain(void);
extern void NNSi_SndPlayerInit(void);
extern void sound_stream_release(struct SoundStream* c);
extern void sound_stream_stop_and_release(struct SoundStream* obj);
extern void sound_stream_set_volume(struct SoundStream* c, int volume);
extern void sound_stream_end_sleep(struct SoundStream* c);
extern void sound_stream_begin_sleep(struct SoundStream* cursor);
extern void sound_stream_stop(struct SoundStream* o);
extern void sound_stream_unlock_channels(struct SoundStream* o);
extern void capture_thread_main(void* arg);
extern void alarm_fired_callback(void* arg);
extern void NNSi_SndCaptureEndSleep(void);
extern void NNSi_SndCaptureBeginSleep(void);
extern void NNSi_SndCaptureStop(void);
extern int NNSi_SndCaptureStart(
        int kind,
        int buffer_l,
        int buffer_r,
        int buffer_size,
        int format,
        int capture_in,
        int capture_out,
        int loop,
        int sample_rate,
        int volume,
        int pan_l,
        int pan_r,
        int num_blocks,
        int callback,
        int callback_arg
);
extern void capture_thread_start(int arg);
extern void NNS_SndCaptureStopEffect(void);
extern int NNS_SndCaptureStartEffect(
        void* buffer,
        unsigned int size,
        int format,
        int sample_rate,
        int num_blocks,
        void* callback,
        void* callback_arg
);
extern void NNSi_SndCaptureMain(void);
extern void NNSi_SndCaptureInit(void);
extern void symbol_dispose_callback(void* mem, u32 size, u32 arc, u32 sound_file_id);
extern void fat_dispose_callback(void* mem, u32 size, u32 arc, u32 sound_file_id);
extern void info_dispose_callback(void* mem, u32 size, u32 arc, u32 sound_file_id);
extern void NNS_SndArcSetFileAddress(u32 sound_file_id, void* address);
extern void* NNS_SndArcGetFileAddress(u32 sound_file_id);
extern int NNS_SndArcReadFile(u32 sound_file_id, void* buffer, u32 size, u32 offset);
extern int NNS_SndArcGetFileSize(unsigned int i);
extern struct List* NNS_SndArcGetGroupInfo(int id);
extern struct SndPlayerInfo* NNS_SndArcGetPlayerInfo(int id);
extern struct SndArchiveInfo* NNS_SndArcGetWaveArcInfo(int id);
extern struct SndArchiveInfo* NNS_SndArcGetSeqArcInfo(int id);
extern void* NNS_SndArcGetSeqArcParam(int seq_arc_no, int idx);
extern int NNS_SndArcGetCurrent(void);
extern int NNS_SndArcSetCurrent(int v);
extern int snd_arc_load_info_tables(NNSSndArc* arc, struct SndHeap* heap, int load_symbols);
extern void NNS_SndArcInit(NNSSndArc* arc, const char* path, struct SndHeap* heap, int load_symbols);
extern void erase_sync(void);
extern s32 new_section(struct SndHeap* heap);
extern s32 init_heap(struct SndHeap* heap, NNSFndHeapHandle frm_heap);
extern void init_heap_section(NNSFndList* level);
extern u32 NNS_SndHeapGetFreeSize(struct SndHeap* heap);
extern void NNS_SndHeapLoadState(struct SndHeap* heap, int level);
extern s32 NNS_SndHeapSaveState(struct SndHeap* heap);
extern void*
NNS_SndHeapAlloc(struct SndHeap* heap, u32 size, SndHeapDisposeCallback callback, u32 arc, u32 sound_file_id);
extern void NNS_SndHeapClear(struct SndHeap* heap);
extern void NNS_SndHeapDestroy(struct SndHeap* heap);
extern struct SndHeap* NNS_SndHeapCreate(u32 addr, u32 size);
extern void wave_arc_dispose_callback(void* mem, u32 size, u32 arc, u32 sound_file_id);
extern void bank_dispose_callback(void* mem, u32 size, u32 arc, u32 sound_file_id);
extern void seq_dispose_callback(void* mem, u32 size, u32 arc, u32 sound_file_id);
extern void dispose_callback(void* mem, int arc, u32 sound_file_id);
extern void* load_wave_arc(u32 sound_file_id, struct SndHeap* heap);
extern void* load_bank(u32 sound_file_id, struct SndHeap* heap);
extern void* load_seq_arc(u32 sound_file_id, struct SndHeap* heap);
extern void* load_seq(u32 sound_file_id, struct SndHeap* heap);
extern void* NNSi_SndArcLoadFile(
        u32 sound_file_id, SndHeapDisposeCallback callback, u32 callback_arc, u32 callback_file_id, struct SndHeap* heap
);
extern int NNS_SndArcLoadBankEx(unsigned int id, int flags, struct SndHeap* heap);
extern int NNS_SndArcLoadSeqEx(unsigned int id, int flags, struct SndHeap* heap);
extern int NNS_SndArcLoadWaveArc(u32 id, struct SndHeap* heap);
extern int NNS_SndArcLoadSeqArc(u32 id, struct SndHeap* heap);
extern int NNS_SndArcLoadGroup(unsigned int id, struct SndHeap* heap);
extern struct SndHeap* alloc_cleared_player_heap(int player_no, NNSSndSeqPlayer* player);
extern void loaded_wave_arc_dispose_callback(void* mem, u32 size, u32 arc, u32 sound_file_id);
extern void loaded_bank_dispose_callback(void* mem, u32 size, u32 arc, u32 sound_file_id);
extern void loaded_seq_dispose_callback(void* mem, u32 size, u32 arc, u32 sound_file_id);
extern int snd_arc_player_start_seq_arc(
        NNSSndHandle* handle,
        int player_no,
        unsigned int bank_no,
        int player_prio,
        struct SeqArcEntry* seq,
        struct SeqArcFile* arc,
        int seqArcNo,
        int index
);
extern int snd_arc_player_start_seq(
        NNSSndHandle* handle,
        int player_no,
        unsigned int bank_no,
        int player_prio,
        Audio::SoundSeqInfoEntry* info,
        int seqNo
);
extern int NNS_SndArcPlayerStartSeqArcEx(
        NNSSndHandle* handle, int player_no, int bank_no, int player_prio, int seq_arc_no, int index
);
extern int NNS_SndArcPlayerStartSeqArc(void* handle, u32 seq_arc_no, int index);
extern int NNS_SndArcPlayerStartSeq(void* thiz, unsigned int id);
extern int NNS_SndArcPlayerSetup(struct SndHeap* heap);
extern void free_command_buffer(void* node);
extern void stream_player_drop_channel_use(StreamPlayer* self);
extern void stream_player_free(StreamPlayer* self);
extern void stream_player_stop(StreamPlayer* stream);
extern void stream_players_end_sleep(void);
extern void stream_players_begin_sleep(void);
extern void stream_players_update(void);
extern struct SeqArcEntry* NNSi_SndSeqArcGetSeqInfo(struct SeqArcFile* obj, int idx);
extern int NNSi_SndFaderIsFinished(NNSSndFader* fader);
extern void NNSi_SndFaderUpdate(NNSSndFader* fader);
extern int NNSi_SndFaderGet(NNSSndFader* fader);
extern void NNSi_SndFaderSet(NNSSndFader* o, int target, int frames);
extern void NNSi_SndFaderInit(NNSSndFader* fader);
}

extern "C" void NNSi_SndFaderInit(NNSSndFader* fader)
{
    fader->target = 0;
    fader->origin = fader->target;
    fader->frame = 0;
    fader->counter = fader->frame;
}

extern "C" void NNSi_SndFaderSet(NNSSndFader* o, int target, int frames)
{
    o->origin = NNSi_SndFaderGet(o);
    o->target = target;
    o->frame = frames;
    o->counter = 0;
}

extern "C" int NNSi_SndFaderGet(NNSSndFader* fader)
{
    int den = fader->frame;
    int number = fader->counter;
    if (number >= den)
        return fader->target;
    {
        int lo = fader->origin;
        int d = fader->target - lo;
        return lo + number * d / den;
    }
}

extern "C" void NNSi_SndFaderUpdate(NNSSndFader* fader)
{
    if (fader->counter < fader->frame) {
        fader->counter += 1;
    }
}

extern "C" int NNSi_SndFaderIsFinished(NNSSndFader* fader)
{
    return fader->counter >= fader->frame;
}

extern "C" struct SeqArcEntry* NNSi_SndSeqArcGetSeqInfo(struct SeqArcFile* obj, int idx)
{
    struct SeqArcEntry* e;
    if (idx < 0)
        return 0;
    if ((u32)idx >= (u32)obj->count)
        return 0;
    e = &obj->arr[idx];
    if (e->offset == -1)
        return 0;
    return e;
}

extern "C" void stream_players_update(void)
{
    int i;
    int t1;
    StreamPlayer* stream = s_stream_players;
    for (i = 0; i < 4; i++) {
        int flags = stream->flags;
        if ((flags << 31) >> 31) {
            if (stream->stop_pending != 0) {
                stream_player_stop(stream);
            } else {
                if ((flags << 29) >> 31) {
                    if (stream->start_ready != 0) {
                        stream->start_channel_timer();
                        {
                            stream->flags |= 2;
                            stream->flags &= ~4;
                        }
                    }
                }
                if (((int)stream->flags << 30) >> 31) {
                    unsigned long t2;
                    NNSi_SndFaderUpdate(&stream->fade);
                    t1 = SNDi_DecibelTable[stream->volume_index];
                    t2 = SNDi_DecibelTable[NNSi_SndFaderGet(&stream->fade) >> 8];
                    t1 = t2 + t1;
                    if (t1 != stream->last_volume) {
                        sound_stream_set_volume(stream, t1);
                        stream->last_volume = t1;
                    }
                    if (((int)stream->flags << 28) >> 31) {
                        if (NNSi_SndFaderIsFinished(&stream->fade)) {
                            stream_player_stop(stream);
                        }
                    }
                }
            }
        }
        stream++;
    }
}

extern "C" void stream_players_begin_sleep(void)
{
    int i;
    for (i = 0; i < 4; i++) {
        if (((int)s_stream_players[i].flags << 30) >> 31) {
            sound_stream_begin_sleep(&s_stream_players[i]);
        }
    }
}

extern "C" void stream_players_end_sleep(void)
{
    int i;
    for (i = 0; i < 4; i++) {
        if (((int)s_stream_players[i].flags << 30) >> 31) {
            sound_stream_end_sleep(&s_stream_players[i]);
        }
    }
}

extern "C" void stream_player_stop(StreamPlayer* stream)
{
    int v = stream->flags;
    if ((v << 30) >> 31)
        sound_stream_stop(stream);
    stream_player_free(stream);
}

extern "C" void stream_player_free(StreamPlayer* self)
{
    if (self->owner_handle != 0) {
        *self->owner_handle = 0;
        self->owner_handle = 0;
    }
    stream_player_drop_channel_use(self);
    if (FS_IsFile(&self->file)) {
        FS_CloseFile(&self->file);
    }
    OSIntrMode saved_irq = OS_DisableInterrupts();
    StreamCommand* node = (StreamCommand*)NNS_FndGetNextListObject(&s_stream_command_list, 0);
    while (node != 0) {
        StreamCommand* next = (StreamCommand*)NNS_FndGetNextListObject(&s_stream_command_list, node);
        if (node->owner_8 == self) {
            NNS_FndRemoveListObject(&s_stream_command_list, node);
            free_command_buffer(node);
        }
        node = next;
    }
    OS_RestoreInterrupts(saved_irq);
    u32* cursor = &self->flags;
    *cursor &= ~1u;
    *cursor &= ~4u;
    *cursor &= ~2u;
}

extern "C" void stream_player_drop_channel_use(StreamPlayer* self)
{
    if (self->use_count == 0)
        return;

    self->use_count -= 1;

    if (self->use_count != 0)
        return;

    sound_stream_unlock_channels(self);
}

extern "C" void free_command_buffer(void* node)
{
    OSIntrMode state;

    state = OS_DisableInterrupts();
    NNS_FndAppendListObject(&s_free_command_list, node);
    OS_RestoreInterrupts(state);
}

extern "C" int NNS_SndArcPlayerSetup(struct SndHeap* heap)
{
    int i;
    NNS_SndArcGetCurrent();
    for (i = 0; i < 32; i++) {
        struct SndPlayerInfo* info = NNS_SndArcGetPlayerInfo(i);
        if (info == 0)
            continue;
        Audio::SeqPlayer::set_playable_seq_count(i, info->seq_max);
        if (info->heap_size == 0)
            continue;
        if (heap == 0)
            continue;
        {
            int j;
            for (j = 0; j < info->seq_max; j++) {
                if (NNS_SndPlayerCreateHeap(i, heap, info->heap_size) == 0)
                    return 0;
            }
        }
    }
    return 1;
}

extern "C" int NNS_SndArcPlayerStartSeq(void* handle, unsigned int seqNo)
{
    Audio::SoundSeqInfoEntry* info = Audio::SoundSeqInfoEntry::get_with_id(seqNo);
    if (!info)
        return 0;
    return snd_arc_player_start_seq(
            (NNSSndHandle*)handle, info->player_number, info->bank_id, info->player_priority, info, seqNo
    );
}

extern "C" int NNS_SndArcPlayerStartSeqArc(void* handle, u32 seqArcNo, int index)
{
    struct SndArchiveInfo* info;
    struct SeqArcFile* arc;
    struct SeqArcEntry* seq;
    info = NNS_SndArcGetSeqArcInfo(seqArcNo);
    if (info == 0)
        return 0;
    arc = (struct SeqArcFile*)NNS_SndArcGetFileAddress(info->sound_file_id);
    if (arc == 0)
        return 0;
    seq = NNSi_SndSeqArcGetSeqInfo(arc, index);
    if (seq == 0)
        return 0;
    return snd_arc_player_start_seq_arc(
            (NNSSndHandle*)handle,
            seq->player_number,
            seq->bank_id,
            seq->player_priority,
            seq,
            arc,
            seqArcNo,
            index
    );
}

extern "C" int NNS_SndArcPlayerStartSeqArcEx(
        NNSSndHandle* handle, int player_no, int bank_no, int player_prio, int seqArcNo, int index
)
{
    struct SndArchiveInfo* info;
    struct SeqArcEntry* seq;
    struct SeqArcFile* arc;
    info = NNS_SndArcGetSeqArcInfo(seqArcNo);
    if (info == 0)
        return 0;
    arc = (struct SeqArcFile*)NNS_SndArcGetFileAddress(info->sound_file_id);
    if (arc == 0)
        return 0;
    seq = NNSi_SndSeqArcGetSeqInfo(arc, index);
    if (seq == 0)
        return 0;
    if (player_prio < 0)
        player_prio = seq->player_priority;
    if (bank_no < 0)
        bank_no = seq->bank_id;
    if (player_no < 0)
        player_no = seq->player_number;
    return snd_arc_player_start_seq_arc(handle, player_no, bank_no, player_prio, seq, arc, seqArcNo, index);
}

extern "C" int snd_arc_player_start_seq(
        NNSSndHandle* handle,
        int player_no,
        unsigned int bank_no,
        int player_prio,
        Audio::SoundSeqInfoEntry* info,
        int seqNo
)
{
    Audio::SoundBankInfoEntry* bank;
    struct SndArchiveInfo* wave_arc_info;
    NNSSndSeqPlayer* player;
    struct SndHeap* heap = 0;
    void* bank_data;
    int i;
    void* seq_data;

    bank = Audio::SoundBankInfoEntry::get_with_id(bank_no);
    if (bank == 0)
        return 0;

    player = NNSi_SndPlayerAllocSeqPlayer(handle, player_no, player_prio);
    if (player == 0)
        return 0;

    bank_data = NNS_SndArcGetFileAddress(bank->sound_file_id);
    if (bank_data == 0) {
        heap = alloc_cleared_player_heap(player_no, player);
        if (heap == 0) {
            NNSi_SndPlayerFreeSeqPlayer(player);
            return 0;
        }
        bank_data = NNSi_SndArcLoadFile(bank->sound_file_id, loaded_bank_dispose_callback, 0, 0, heap);
        if (bank_data == 0) {
            NNSi_SndPlayerFreeSeqPlayer(player);
            return 0;
        }
    }

    for (i = 0; i < 4; i++) {
        u16 wave_arc_no = bank->wave_archive_ids[i];
        if (wave_arc_no != SND_WAVE_ARC_NONE) {
            void* wave_arc;
            wave_arc_info = NNS_SndArcGetWaveArcInfo(wave_arc_no);
            if (wave_arc_info == 0) {
                NNSi_SndPlayerFreeSeqPlayer(player);
                return 0;
            }
            wave_arc = NNS_SndArcGetFileAddress(wave_arc_info->sound_file_id);
            if (wave_arc == 0) {
                if (heap == 0) {
                    heap = alloc_cleared_player_heap(player_no, player);
                    if (heap == 0) {
                        NNSi_SndPlayerFreeSeqPlayer(player);
                        return 0;
                    }
                }
                wave_arc = NNSi_SndArcLoadFile(
                        wave_arc_info->sound_file_id, loaded_wave_arc_dispose_callback, 0, 0, heap
                );
                if (wave_arc == 0) {
                    NNSi_SndPlayerFreeSeqPlayer(player);
                    return 0;
                }
            }
            SND_AssignWaveArc((struct SNDBankData*)bank_data, i, (struct SNDWaveArc*)wave_arc);
        }
    }

    seq_data = NNS_SndArcGetFileAddress(info->sound_file_id);
    if (seq_data == 0) {
        if (heap == 0) {
            heap = alloc_cleared_player_heap(player_no, player);
            if (heap == 0) {
                NNSi_SndPlayerFreeSeqPlayer(player);
                return 0;
            }
        }
        seq_data = NNSi_SndArcLoadFile(info->sound_file_id, loaded_seq_dispose_callback, 0, 0, heap);
        if (seq_data == 0) {
            NNSi_SndPlayerFreeSeqPlayer(player);
            return 0;
        }
    }

    NNSi_SndPlayerStartSeq(
            player,
            (char*)seq_data + ((struct SeqFile*)seq_data)->base_offset,
            0,
            (struct SNDBankData*)bank_data
    );
    NNS_SndPlayerSetInitialVolume(handle, info->volume);
    NNS_SndPlayerSetChannelPriority(handle, info->channel_priority);
    NNS_SndPlayerSetSeqNo(handle, seqNo);
    return 1;
}

extern "C" int snd_arc_player_start_seq_arc(
        NNSSndHandle* handle,
        int player_no,
        unsigned int bank_no,
        int player_prio,
        struct SeqArcEntry* seq,
        struct SeqArcFile* arc,
        int seqArcNo,
        int index
)
{
    Audio::SoundBankInfoEntry* bank;
    NNSSndSeqPlayer* player;
    void* bank_data;
    int i;

    bank = Audio::SoundBankInfoEntry::get_with_id(bank_no);
    if (bank == 0)
        return 0;
    player = NNSi_SndPlayerAllocSeqPlayer(handle, player_no, player_prio);
    if (player == 0)
        return 0;
    bank_data = NNS_SndArcGetFileAddress(bank->sound_file_id);
    if (bank_data == 0) {
        NNSi_SndPlayerFreeSeqPlayer(player);
        return 0;
    }
    for (i = 0; i < 4; i++) {
        unsigned int wave_arc_no = bank->wave_archive_ids[i];
        struct SndArchiveInfo* info;
        void* wave_arc;
        if (wave_arc_no != SND_WAVE_ARC_NONE) {
            info = NNS_SndArcGetWaveArcInfo(wave_arc_no);
            if (info == 0) {
                NNSi_SndPlayerFreeSeqPlayer(player);
                return 0;
            }
            wave_arc = NNS_SndArcGetFileAddress(info->sound_file_id);
            if (wave_arc == 0) {
                NNSi_SndPlayerFreeSeqPlayer(player);
                return 0;
            }
            SND_AssignWaveArc((struct SNDBankData*)bank_data, i, (struct SNDWaveArc*)wave_arc);
        }
    }
    NNSi_SndPlayerStartSeq(
            player, (char*)arc + arc->base_offset, seq->offset, (struct SNDBankData*)bank_data
    );
    NNS_SndPlayerSetInitialVolume(handle, seq->volume);
    NNS_SndPlayerSetChannelPriority(handle, seq->channel_priority);
    NNS_SndPlayerSetSeqArcNo(handle, seqArcNo, index);
    return 1;
}

extern "C" void loaded_seq_dispose_callback(void* mem, u32 size, u32 arc, u32 sound_file_id)
{
    SND_InvalidateSeqData(mem, (u8*)mem + size);
}

extern "C" void loaded_bank_dispose_callback(void* mem, u32 size, u32 arc, u32 sound_file_id)
{
    SND_InvalidateBankData(mem, (u8*)mem + size);
    SND_DestroyBank((struct SNDBankData*)mem);
}

extern "C" void loaded_wave_arc_dispose_callback(void* mem, u32 size, u32 arc, u32 sound_file_id)
{
    SND_InvalidateWaveData(mem, (u8*)mem + size);
    SND_DestroyWaveArc((struct SNDWaveArc*)mem);
}

extern "C" struct SndHeap* alloc_cleared_player_heap(int player_no, NNSSndSeqPlayer* player)
{
    struct SndHeap* heap = NNSi_SndPlayerAllocHeap(player_no, player);
    if (heap) {
        NNS_SndHeapClear(heap);
    }
    return heap;
}

extern "C" int NNS_SndArcLoadGroup(unsigned int id, struct SndHeap* heap)
{
    struct List* l;
    unsigned int i;
    struct Entry* e;

    l = NNS_SndArcGetGroupInfo(id);
    if (!l)
        return 0;

    i = 0;
    if (i < l->count) {
        e = l->entries;
        do {
            switch (e->kind) {
                case 0:
                    if (NNS_SndArcLoadSeqEx(e->w, e->b1, heap) == 0)
                        return 0;
                    break;
                case SND_ARC_ITEM_SEQ_ARC:
                    if (NNS_SndArcLoadSeqArc(e->w, heap) == 0)
                        return 0;
                    break;
                case 1:
                    if (NNS_SndArcLoadBankEx(e->w, e->b1, heap) == 0)
                        return 0;
                    break;
                case SND_ARC_ITEM_WAVE_ARC:
                    if (NNS_SndArcLoadWaveArc(e->w, heap) == 0)
                        return 0;
                    break;
            }
            i++;
            e++;
        } while (i < l->count);
    }

    return 1;
}

extern "C" int NNS_SndArcLoadSeqArc(u32 id, struct SndHeap* heap)
{
    struct SndArchiveInfo* info = NNS_SndArcGetSeqArcInfo(id);
    if (info == 0)
        return 0;
    return load_seq_arc(info->sound_file_id, heap) != 0;
}

extern "C" int NNS_SndArcLoadWaveArc(u32 id, struct SndHeap* heap)
{
    struct SndArchiveInfo* info = NNS_SndArcGetWaveArcInfo(id);
    if (info == 0)
        return 0;
    return load_wave_arc(info->sound_file_id, heap) != 0;
}

extern "C" int NNS_SndArcLoadSeqEx(unsigned int id, int flags, struct SndHeap* heap)
{
    Audio::SoundSeqInfoEntry* seq;
    Audio::SoundBankInfoEntry* bank;
    void* bank_data = 0;
    int i;

    seq = Audio::SoundSeqInfoEntry::get_with_id(id);
    if (!seq)
        return 0;
    bank = Audio::SoundBankInfoEntry::get_with_id(seq->bank_id);
    if (!bank)
        return 0;

    if (flags & 2) {
        bank_data = load_bank(bank->sound_file_id, heap);
        if (!bank_data)
            return 0;
    }
    if (flags & 4) {
        for (i = 0; i < SND_BANK_NUM_WAVE_ARCS; i++) {
            u16 id2 = bank->wave_archive_ids[i];
            if (id2 != SND_WAVE_ARC_NONE) {
                struct SndArchiveInfo* info = NNS_SndArcGetWaveArcInfo(id2);
                void* wave_arc;
                if (!info)
                    return 0;
                wave_arc = load_wave_arc(info->sound_file_id, heap);
                if (!wave_arc)
                    return 0;
                if (bank_data != 0)
                    SND_AssignWaveArc((struct SNDBankData*)bank_data, i, (struct SNDWaveArc*)wave_arc);
            }
        }
    }
    if (flags & 1) {
        void* seq_data = load_seq(seq->sound_file_id, heap);
        if (!seq_data)
            return 0;
    }
    return 1;
}

extern "C" int NNS_SndArcLoadBankEx(unsigned int id, int flags, struct SndHeap* heap)
{
    Audio::SoundBankInfoEntry* entry;
    void* bank_data;
    int i;

    bank_data = 0;
    entry = Audio::SoundBankInfoEntry::get_with_id(id);
    if (entry == 0)
        return 0;

    if (flags & 2) {
        bank_data = load_bank(entry->sound_file_id, heap);
        if (bank_data == 0)
            return 0;
    }

    if (flags & 4) {
        for (i = 0; i < SND_BANK_NUM_WAVE_ARCS; i++) {
            if (entry->wave_archive_ids[i] != SND_WAVE_ARC_NONE) {
                struct SndArchiveInfo* info;
                void* wave_arc;
                info = NNS_SndArcGetWaveArcInfo(entry->wave_archive_ids[i]);
                if (info == 0)
                    return 0;
                wave_arc = load_wave_arc(info->sound_file_id, heap);
                if (wave_arc == 0)
                    return 0;
                if (bank_data != 0) {
                    SND_AssignWaveArc((struct SNDBankData*)bank_data, i, (struct SNDWaveArc*)wave_arc);
                }
            }
        }
    }
    return 1;
}

extern "C" void* NNSi_SndArcLoadFile(
        u32 sound_file_id, SndHeapDisposeCallback callback, u32 callback_arc, u32 callback_file_id, struct SndHeap* heap
)
{
    int size = NNS_SndArcGetFileSize(sound_file_id);
    void* buffer;
    if (size == 0)
        return 0;
    buffer = NNS_SndHeapAlloc(heap, size + 0x20, callback, callback_arc, callback_file_id);
    if (buffer == 0)
        return 0;
    if (size != NNS_SndArcReadFile(sound_file_id, buffer, size, 0))
        return 0;
    DC_StoreRange(buffer, size);
    return buffer;
}

extern "C" void* load_seq(u32 sound_file_id, struct SndHeap* heap)
{
    void* data = NNS_SndArcGetFileAddress(sound_file_id);
    if (data == 0) {
        data = NNSi_SndArcLoadFile(sound_file_id, seq_dispose_callback, NNS_SndArcGetCurrent(), sound_file_id, heap);
        if (data != 0) {
            NNS_SndArcSetFileAddress(sound_file_id, data);
        }
    }
    return data;
}

extern "C" void* load_seq_arc(u32 sound_file_id, struct SndHeap* heap)
{
    void* data = NNS_SndArcGetFileAddress(sound_file_id);
    if (data == 0) {
        data = NNSi_SndArcLoadFile(sound_file_id, seq_dispose_callback, NNS_SndArcGetCurrent(), sound_file_id, heap);
        if (data != 0) {
            NNS_SndArcSetFileAddress(sound_file_id, data);
        }
    }
    return data;
}

extern "C" void* load_bank(u32 sound_file_id, struct SndHeap* heap)
{
    void* data = NNS_SndArcGetFileAddress(sound_file_id);
    if (data == 0) {
        data = NNSi_SndArcLoadFile(sound_file_id, bank_dispose_callback, NNS_SndArcGetCurrent(), sound_file_id, heap);
        if (data != 0) {
            NNS_SndArcSetFileAddress(sound_file_id, data);
        }
    }
    return data;
}

extern "C" void* load_wave_arc(u32 sound_file_id, struct SndHeap* heap)
{
    void* data = NNS_SndArcGetFileAddress(sound_file_id);
    if (data == 0) {
        data = NNSi_SndArcLoadFile(sound_file_id, wave_arc_dispose_callback, NNS_SndArcGetCurrent(), sound_file_id, heap);
        if (data != 0) {
            NNS_SndArcSetFileAddress(sound_file_id, data);
        }
    }
    return data;
}

extern "C" void dispose_callback(void* mem, int arc, u32 sound_file_id)
{
    int prev;
    OSIntrMode saved_irq;
    saved_irq = OS_DisableInterrupts();
    prev = NNS_SndArcSetCurrent(arc);
    if (mem == NNS_SndArcGetFileAddress(sound_file_id)) {
        NNS_SndArcSetFileAddress(sound_file_id, 0);
    }
    NNS_SndArcSetCurrent(prev);
    OS_RestoreInterrupts(saved_irq);
}

extern "C" void seq_dispose_callback(void* mem, u32 size, u32 arc, u32 sound_file_id)
{
    dispose_callback(mem, arc, sound_file_id);
    SND_InvalidateSeqData(mem, (u8*)mem + size);
}

extern "C" void bank_dispose_callback(void* mem, u32 size, u32 arc, u32 sound_file_id)
{
    dispose_callback(mem, arc, sound_file_id);
    SND_InvalidateBankData(mem, (u8*)mem + size);
    SND_DestroyBank((struct SNDBankData*)mem);
}

extern "C" void wave_arc_dispose_callback(void* mem, u32 size, u32 arc, u32 sound_file_id)
{
    dispose_callback(mem, arc, sound_file_id);
    SND_InvalidateWaveData(mem, (u8*)mem + size);
    SND_DestroyWaveArc((struct SNDWaveArc*)mem);
}

extern "C" struct SndHeap* NNS_SndHeapCreate(u32 addr, u32 size)
{
    u32 end = addr + size;
    u32 aligned = (addr + 3) & ~3u;
    NNSFndHeapHandle frm_heap;
    if (aligned > end)
        return 0;
    if (end - aligned < sizeof(struct SndHeap))
        return 0;
    frm_heap = NNS_FndCreateFrmHeapEx(
            (void*)(aligned + sizeof(struct SndHeap)), (end - aligned) - sizeof(struct SndHeap), 0
    );
    if (frm_heap == 0)
        return 0;
    if (init_heap((struct SndHeap*)aligned, frm_heap) != 0)
        return (struct SndHeap*)aligned;
    NNS_FndDestroyFrmHeap(frm_heap);
    return 0;
}

extern "C" void NNS_SndHeapDestroy(struct SndHeap* heap)
{
    NNS_SndHeapClear(heap);
    NNS_FndDestroyFrmHeap(heap->frm_heap);
}

extern "C" void NNS_SndHeapClear(struct SndHeap* heap)
{
    NNSFndList* level;
    struct SndHeapBlock* heap_block;
    level = (NNSFndList*)NNS_FndGetPrevListObject(&heap->levels, 0);
    if (level != 0) {
        do {
            heap_block = (struct SndHeapBlock*)NNS_FndGetPrevListObject(level, 0);
            while (heap_block != 0) {
                if (heap_block->callback != 0) {
                    heap_block->callback(
                            heap_block->mem, heap_block->size, heap_block->arc, heap_block->sound_file_id
                    );
                }
                heap_block = (struct SndHeapBlock*)NNS_FndGetPrevListObject(level, heap_block);
            }
            NNS_FndRemoveListObject(&heap->levels, level);
            level = (NNSFndList*)NNS_FndGetPrevListObject(&heap->levels, 0);
        } while (level != 0);
    }
    NNS_FndFreeToFrmHeap(heap->frm_heap, NNS_FND_FRMHEAP_FREE_ALL);
    erase_sync();
    new_section(heap);
}

extern "C" void*
NNS_SndHeapAlloc(struct SndHeap* heap, u32 size, SndHeapDisposeCallback callback, u32 arc, u32 sound_file_id)
{
    struct SndHeapBlock* heap_block;
    NNSFndList* level;

    heap_block = (struct SndHeapBlock*)NNS_FndAllocFromFrmHeapEx(
            heap->frm_heap, ((size + 0x1f) & ~0x1fu) + 0x20, 0x20
    );
    if (heap_block == 0)
        return 0;

    level = (NNSFndList*)NNS_FndGetPrevListObject(&heap->levels, 0);
    heap_block->size = size;
    heap_block->callback = callback;
    heap_block->arc = arc;
    heap_block->sound_file_id = sound_file_id;
    NNS_FndAppendListObject(level, heap_block);

    return heap_block->mem;
}

extern "C" s32 NNS_SndHeapSaveState(struct SndHeap* heap)
{
    u16 level = heap->levels.numObjects;
    NNSFndHeapHandle frm_heap = heap->frm_heap;
    if (!NNS_FndRecordStateForFrmHeap(frm_heap, level)) {
        return ~0;
    }
    if (new_section(heap)) {
        return (u32)heap->levels.numObjects - 1;
    }
    NNS_FndFreeByStateToFrmHeap(heap->frm_heap, 0);
    return ~0;
}

extern "C" void NNS_SndHeapLoadState(struct SndHeap* heap, int level)
{
    struct SndHeapBlock* heap_block;
    NNSFndList* top;

    heap_block = 0;
    if (level == 0) {
        NNS_SndHeapClear(heap);
        return;
    }
    if (level < heap->levels.numObjects) {
        do {
            top = (NNSFndList*)NNS_FndGetPrevListObject(&heap->levels, 0);
            heap_block = (struct SndHeapBlock*)NNS_FndGetPrevListObject(top, heap_block);
            while (heap_block != 0) {
                if (heap_block->callback != 0) {
                    heap_block->callback(
                            heap_block->mem, heap_block->size, heap_block->arc, heap_block->sound_file_id
                    );
                }
                heap_block = (struct SndHeapBlock*)NNS_FndGetPrevListObject(top, heap_block);
            }
            NNS_FndRemoveListObject(&heap->levels, top);
        } while (level < heap->levels.numObjects);
    }
    NNS_FndFreeByStateToFrmHeap(heap->frm_heap, level);
    erase_sync();
    NNS_FndRecordStateForFrmHeap(heap->frm_heap, heap->levels.numObjects);
    new_section(heap);
}

extern "C" u32 NNS_SndHeapGetFreeSize(struct SndHeap* heap)
{
    u32 size;
    size = NNS_FndGetAllocatableSizeForFrmHeapEx(heap->frm_heap, 0x20);
    if (size < 0x20)
        return 0;
    size -= 0x20;
    size &= ~0x1fu;
    return size;
}

extern "C" void init_heap_section(NNSFndList* level)
{
    NNS_FndInitList(level, 0);
}

extern "C" s32 init_heap(struct SndHeap* heap, NNSFndHeapHandle frm_heap)
{
    NNS_FndInitList(&heap->levels, 0xc);
    heap->frm_heap = frm_heap;
    if (new_section(heap)) {
        return 1;
    }
    return 0;
}

extern "C" s32 new_section(struct SndHeap* heap)
{
    NNSFndList* level = (NNSFndList*)NNS_FndAllocFromFrmHeapEx(heap->frm_heap, 0x14, 4);
    if (!level) {
        return 0;
    }
    init_heap_section(level);
    NNS_FndAppendListObject(&heap->levels, level);
    return 1;
}

extern "C" void erase_sync(void)
{
    u32 r = SND_GetCurrentCommandTag();
    SND_FlushCommand(1);
    SND_WaitForCommandProc(r);
}

extern "C" void NNS_SndArcInit(NNSSndArc* arc, const char* path, struct SndHeap* heap, int load_symbols)
{
    arc->info = 0;
    arc->file_table = 0;
    arc->symbol_block = 0;
    FS_ConvertPathToFileID(&arc->sound_file_id, path);
    FS_InitFile(&arc->file);
    FS_OpenFileFast(&arc->file, arc->sound_file_id);
    FS_ReadFile(&arc->file, arc, 0x30);
    if (heap != 0)
        snd_arc_load_info_tables(arc, heap, load_symbols);
    s_current = arc;
}

extern "C" int snd_arc_load_info_tables(NNSSndArc* arc, struct SndHeap* heap, int load_symbols)
{
    unsigned int sz;
    int r;
    arc->info = NNS_SndHeapAlloc(heap, arc->info_size, info_dispose_callback, (u32)arc, 0);
    if (arc->info == 0)
        return 0;
    arc->file_table
            = (struct Hdr84*)NNS_SndHeapAlloc(heap, arc->file_table_size, fat_dispose_callback, (u32)arc, 0);
    if (arc->file_table == 0)
        return 0;
    if (load_symbols != 0 && (sz = arc->symbol_size) != 0) {
        arc->symbol_block = NNS_SndHeapAlloc(heap, sz, symbol_dispose_callback, (u32)arc, 0);
        if (arc->symbol_block == 0)
            return 0;
    }
    if (FS_SeekFile(&arc->file, arc->info_offset, FS_SEEK_SET) == 0)
        return 0;
    r = FS_ReadFile(&arc->file, arc->info, arc->info_size);
    if (r != arc->info_size)
        return 0;
    if (FS_SeekFile(&arc->file, arc->file_table_offset, FS_SEEK_SET) == 0)
        return 0;
    r = FS_ReadFile(&arc->file, arc->file_table, arc->file_table_size);
    if (r != arc->file_table_size)
        return 0;
    if (load_symbols != 0 && arc->symbol_size != 0) {
        if (FS_SeekFile(&arc->file, arc->symbol_offset, FS_SEEK_SET) == 0)
            return 0;
        r = FS_ReadFile(&arc->file, arc->symbol_block, arc->symbol_size);
        if (r != arc->symbol_size)
            return 0;
    }
    return 1;
}

extern "C" int NNS_SndArcSetCurrent(int v)
{
    int old = ((int)s_current);
    s_current = (NNSSndArc*)v;
    return old;
}

extern "C" int NNS_SndArcGetCurrent(void)
{
    return ((int)s_current);
}

extern "C" void* NNS_SndArcGetSeqArcParam(int seq_arc_no, int idx)
{
    struct SndArchiveInfo* info;
    struct SeqArcFile* seq_arc;
    struct SeqArcEntry* seq;

    info = NNS_SndArcGetSeqArcInfo(seq_arc_no);
    if (info == 0)
        return 0;
    seq_arc = (struct SeqArcFile*)NNS_SndArcGetFileAddress(info->sound_file_id);
    if (seq_arc == 0)
        return 0;
    seq = NNSi_SndSeqArcGetSeqInfo(seq_arc, idx);
    if (seq == 0)
        return 0;
    return &seq->bank_id;
}

Audio::SoundSeqInfoEntry* Audio::SoundSeqInfoEntry::get_with_id(int id)
{
    NNSSndArc* root = s_current;
    char* sub = (char*)root->info;
    int off = ((struct SndInfoBlock*)sub)->seq_table;
    char* tbl = (off == 0) ? 0 : sub + off;
    if (tbl == 0)
        return 0;
    if (id < 0)
        return 0;
    SoundOffsetTable* table = (SoundOffsetTable*)tbl;
    if (id >= table->count)
        return 0;
    int v = table->offset[id];
    char* base = (char*)root->info;
    return (v == 0) ? 0 : (SoundSeqInfoEntry*)(base + v);
}

extern "C" struct SndArchiveInfo* NNS_SndArcGetSeqArcInfo(int id)
{
    NNSSndArc* root = s_current;
    char* sub = (char*)root->info;
    int off = ((struct SndInfoBlock*)sub)->seq_arc_table;
    char* tbl = (off == 0) ? 0 : sub + off;
    if (tbl == 0)
        return 0;
    if (id < 0)
        return 0;
    SoundOffsetTable* table = (SoundOffsetTable*)tbl;
    if (id >= table->count)
        return 0;
    int v = table->offset[id];
    char* base = (char*)root->info;
    return (v == 0) ? 0 : (struct SndArchiveInfo*)(base + v);
}

Audio::SoundBankInfoEntry* Audio::SoundBankInfoEntry::get_with_id(int id)
{
    NNSSndArc* root = s_current;
    char* sub = (char*)root->info;
    int off = ((struct SndInfoBlock*)sub)->bank_table;
    char* tbl = (off == 0) ? 0 : sub + off;
    if (tbl == 0)
        return 0;
    if (id < 0)
        return 0;
    SoundOffsetTable* table = (SoundOffsetTable*)tbl;
    if (id >= table->count)
        return 0;
    int v = table->offset[id];
    char* base = (char*)root->info;
    return (v == 0) ? 0 : (SoundBankInfoEntry*)(base + v);
}

extern "C" struct SndArchiveInfo* NNS_SndArcGetWaveArcInfo(int id)
{
    NNSSndArc* root = s_current;
    char* sub = (char*)root->info;
    int off = ((struct SndInfoBlock*)sub)->wave_arc_table;
    char* tbl = (off == 0) ? 0 : sub + off;
    if (tbl == 0)
        return 0;
    if (id < 0)
        return 0;
    SoundOffsetTable* table = (SoundOffsetTable*)tbl;
    if (id >= table->count)
        return 0;
    int v = table->offset[id];
    char* base = (char*)root->info;
    return (v == 0) ? 0 : (struct SndArchiveInfo*)(base + v);
}

extern "C" struct SndPlayerInfo* NNS_SndArcGetPlayerInfo(int id)
{
    NNSSndArc* root = s_current;
    char* sub = (char*)root->info;
    int off = ((struct SndInfoBlock*)sub)->player_table;
    char* tbl = (off == 0) ? 0 : sub + off;
    if (tbl == 0)
        return 0;
    if (id < 0)
        return 0;
    SoundOffsetTable* table = (SoundOffsetTable*)tbl;
    if (id >= table->count)
        return 0;
    int v = table->offset[id];
    char* base = (char*)root->info;
    return (v == 0) ? 0 : (struct SndPlayerInfo*)(base + v);
}

extern "C" struct List* NNS_SndArcGetGroupInfo(int id)
{
    NNSSndArc* root = s_current;
    char* sub = (char*)root->info;
    int off = ((struct SndInfoBlock*)sub)->group_table;
    char* tbl = (off == 0) ? 0 : sub + off;
    if (tbl == 0)
        return 0;
    if (id < 0)
        return 0;
    SoundOffsetTable* table = (SoundOffsetTable*)tbl;
    if (id >= table->count)
        return 0;
    int v = table->offset[id];
    char* base = (char*)root->info;
    return (v == 0) ? 0 : (struct List*)(base + v);
}

extern "C" int NNS_SndArcGetFileSize(unsigned int i)
{
    struct Hdr84* h = s_current->file_table;
    if (i >= (unsigned int)h->count)
        return 0;
    return h->entries[i].size;
}

extern "C" int NNS_SndArcReadFile(u32 sound_file_id, void* buffer, u32 size, u32 offset)
{
    NNSSndArc* arc = s_current;
    struct Hdr84* fat = arc->file_table;
    struct FatEntry* entry;
    u32 available;

    if (sound_file_id >= (u32)fat->count)
        return -1;

    entry = &fat->entries[sound_file_id];
    available = (u32)entry->size - offset;
    if (size > available)
        size = available;

    if (FS_SeekFile(&arc->file, entry->offset + offset, FS_SEEK_SET) == 0)
        return -1;

    return FS_ReadFile(&arc->file, buffer, size);
}

extern "C" void* NNS_SndArcGetFileAddress(u32 sound_file_id)
{
    struct Hdr84* h = s_current->file_table;
    if (sound_file_id >= (unsigned int)h->count)
        return 0;
    return h->entries[sound_file_id].address;
}

extern "C" void NNS_SndArcSetFileAddress(u32 sound_file_id, void* address)
{
    s_current->file_table->entries[sound_file_id].address = address;
}

extern "C" void info_dispose_callback(void* mem, u32 size, u32 arc, u32 sound_file_id)
{
    ((NNSSndArc*)arc)->info = 0;
}

extern "C" void fat_dispose_callback(void* mem, u32 size, u32 arc, u32 sound_file_id)
{
    ((NNSSndArc*)arc)->file_table = 0;
}

extern "C" void symbol_dispose_callback(void* mem, u32 size, u32 arc, u32 sound_file_id)
{
    ((NNSSndArc*)arc)->symbol_block = 0;
}

extern "C" void NNSi_SndCaptureInit(void)
{
    s_capture_thread_started = 0;
    s_capture_stream.active = (0);
}

extern "C" void NNSi_SndCaptureMain(void)
{
    CaptureStream* capture = &s_capture_stream;
    NNSSndFader* sub;
    int v;
    if (capture->active == 0)
        return;
    if (capture->kind != 0)
        return;
    sub = &capture->fade;
    NNSi_SndFaderUpdate(sub);
    if (capture->stop_after_fade != 0) {
        if (NNSi_SndFaderIsFinished(sub) != 0) {
            NNSi_SndCaptureStop();
            return;
        }
    }
    v = NNSi_SndFaderGet(sub) >> 8;
    if (v == capture->volume)
        return;
    SND_SetChannelVolume(capture->timer_channels, v, 0);
    capture->volume = v;
}

extern "C" int NNS_SndCaptureStartEffect(
        void* buffer,
        unsigned int size,
        int format,
        int sample_rate,
        int num_blocks,
        void* callback,
        void* callback_arg
)
{
    volatile int z;
    NNS_SndCaptureStopEffect();
    if (s_capture_stream.active != 0)
        return 0;
    z = 0;
    MI_CpuFill32(buffer, z, size);
    DC_FlushRange(buffer, size);
    return NNSi_SndCaptureStart(
            1,
            (int)buffer,
            (int)buffer + (size >> 1),
            size >> 1,
            format,
            0,
            0,
            1,
            sample_rate,
            0x7f,
            0,
            0x7f,
            num_blocks,
            (int)callback,
            (int)callback_arg
    );
}

extern "C" void NNS_SndCaptureStopEffect(void)
{
    if (s_capture_stream.active == 0)
        return;
    if (s_capture_stream.kind != 1)
        return;
    NNSi_SndCaptureStop();
}

extern "C" void capture_thread_start(int arg)
{
    if (s_capture_thread_started != 0)
        return;
    s_capture_message_index = 0;
    OS_InitMessageQueue(&s_capture_queue, s_capture_queue_messages, 8);
    OS_CreateThread(&s_capture_thread, capture_thread_main, 0, &s_current, 0x400, arg);
    s_capture_thread_started = 1;
    OS_WakeupThreadDirect(&s_capture_thread);
}

extern "C" int NNSi_SndCaptureStart(
        int kind,
        int buffer_l,
        int buffer_r,
        int buffer_size,
        int format,
        int capture_in,
        int capture_out,
        int loop,
        int sample_rate,
        int volume,
        int pan_l,
        int pan_r,
        int num_blocks,
        int callback,
        int callback_arg
)
{
    s32 mode = 0;
    s32 align;
    s32 total;
    s32 blocks;
    int block_size;
    s32 wave_format;
    s32 capture_format;
    int alarm_mask;
    int size;
    s32 loop_enabled;
    s32 channel_volume;
    u32 queue_words;
    s32 is_pcm8;
    int handle;
    s32 chunk;
    CaptureStream* capture;

    size = (int)((buffer_size) & ~0ULL);
    loop_enabled = (int)((loop) & ~0ULL);
    channel_volume = (int)((volume) & ~0ULL);

    handle = -1;
    capture = &s_capture_stream;
    DC_FlushRange((void*)buffer_l, size);
    DC_FlushRange((void*)buffer_r, size);
    is_pcm8 = format == 1;
    align = 0xffb0ff / sample_rate;
    if (callback != 0) {
        block_size = size;
        if (is_pcm8 == 0)
            block_size = size >> 1;
        align = (align + 0x10) & ~0x1f;
        blocks = align >> 5;
        block_size = block_size / num_blocks;
        total = blocks * block_size;
        chunk = 0x20;
        if (is_pcm8 == 0)
            chunk = chunk >> 1;
        chunk = chunk * blocks;
    }
    {
        wave_format = is_pcm8 != 0 ? WAVE_FORMAT_PCM8 : WAVE_FORMAT_PCM16;
        capture_format = is_pcm8 != 0 ? CAPTURE_FORMAT_PCM8 : CAPTURE_FORMAT_PCM16;
        if (kind != 2)
            mode = 0xa;
        if (callback != 0) {
            handle = NNS_SndAllocAlarm();
            if (handle < 0)
                return 0;
        }
        if (NNS_SndLockCapture(3) == 0) {
            if (handle >= 0)
                NNS_SndFreeAlarm(handle);
            return 0;
        }
        if (NNS_SndLockChannel(0xa) == 0) {
            if (handle >= 0)
                NNS_SndFreeAlarm(handle);
            NNS_SndUnlockCapture(3);
            return 0;
        }
        queue_words = (u32)size >> 2;
        SND_SetupChannelPcm(
                1,
                wave_format,
                (void*)buffer_l,
                loop_enabled != 0 ? 1 : 2,
                0,
                queue_words,
                channel_volume,
                0,
                align,
                pan_l
        );
        SND_SetupCapture(
                0, capture_format, (void*)buffer_l, queue_words, loop_enabled, capture_in, capture_out
        );
        SND_SetupChannelPcm(
                3,
                wave_format,
                (void*)buffer_r,
                loop_enabled != 0 ? 1 : 2,
                0,
                queue_words,
                channel_volume,
                0,
                align,
                pan_r
        );
        SND_SetupCapture(
                1, capture_format, (void*)buffer_r, queue_words, loop_enabled, capture_in, capture_out
        );
        if (handle >= 0) {
            SND_SetupAlarm(handle, total + chunk, total, alarm_fired_callback, capture);
        }
        if (kind == 1) {
            SND_SetOutputSelector(3, 3, 1, 1);
        }
        if (handle >= 0)
            alarm_mask = 1 << handle;
        else
            alarm_mask = 0;
        SND_StartTimer(mode, 3, alarm_mask, 0);
        capture->active = 1;
        capture->kind = kind;
        capture->channel_mask = 0xa;
        capture->timer_channels = mode;
        capture->capture_mask = 3;
        capture->alarm = handle;
        capture->format = format;
        capture->buffer_l = buffer_l;
        capture->buffer_r = buffer_r;
        capture->buffer_size = size;
        capture->block_index = 0;
        capture->num_blocks = num_blocks;
        capture->callback = (void (*)(int, int, int, int, int))callback;
        capture->callback_arg = callback_arg;
        capture->volume = channel_volume;
        NNSi_SndFaderInit(&capture->fade);
        NNSi_SndFaderSet(&capture->fade, channel_volume << 8, 1);
        capture->stop_after_fade = 0;
        return 1;
    }
}

extern "C" void NNSi_SndCaptureStop(void)
{
    struct CaptureStream* capture = &s_capture_stream;
    int has = (capture->alarm >= 0);
    int bit_mask = has ? (1 << capture->alarm) : 0;

    SND_StopTimer(capture->timer_channels, capture->capture_mask, bit_mask, 0);
    if (has) {
        u32 x = SND_GetCurrentCommandTag();
        SND_FlushCommand(1);
        SND_WaitForCommandProc(x);
        while (OS_ReceiveMessage(&s_capture_queue, 0, 0) != 0) {
        }
    }
    if (capture->capture_mask != 0)
        NNS_SndUnlockCapture(capture->capture_mask);
    if (capture->channel_mask != 0)
        NNS_SndUnlockChannel(capture->channel_mask);
    if (has)
        NNS_SndFreeAlarm(capture->alarm);
    if (capture->kind == 1)
        SND_SetOutputSelector(0, 0, 0, 0);
    capture->active = 0;
}

extern "C" void NNSi_SndCaptureBeginSleep(void)
{
    struct CaptureStream* wfs_state = &s_capture_stream;
    int sh;
    int bit_mask;
    u32 cursor;
    if (wfs_state->active == 0)
        return;
    sh = wfs_state->alarm;
    if (sh >= 0)
        bit_mask = 1 << sh;
    else
        bit_mask = 0;
    SND_StopTimer(wfs_state->timer_channels, wfs_state->capture_mask, bit_mask, 0);
    cursor = SND_GetCurrentCommandTag();
    SND_FlushCommand(1);
    SND_WaitForCommandProc(cursor);
}

extern "C" void NNSi_SndCaptureEndSleep(void)
{
    CaptureStream* capture = &s_capture_stream;
    volatile int a;
    volatile int b;
    if (capture->active == 0)
        return;
    capture->block_index = 0;
    a = 0;
    MI_CpuFill32((void*)capture->buffer_l, a, capture->buffer_size);
    b = 0;
    MI_CpuFill32((void*)capture->buffer_r, b, capture->buffer_size);
    DC_FlushRange((void*)capture->buffer_l, capture->buffer_size);
    DC_FlushRange((void*)capture->buffer_r, capture->buffer_size);
    {
        int sh = capture->alarm;
        int bit_mask = (sh >= 0) ? (1 << sh) : 0;
        SND_StartTimer(capture->timer_channels, capture->capture_mask, bit_mask, 0);
    }
}

extern "C" void alarm_fired_callback(void* arg)
{
    struct CaptureStream* capture = (struct CaptureStream*)arg;
    int block_size = capture->buffer_size / capture->num_blocks;
    int block_offset = block_size * capture->block_index;
    int block_l = capture->buffer_l + block_offset;
    int block_r = capture->buffer_r + block_offset;

    if (s_capture_thread_started != 0) {
        struct CaptureMessage* slot = &s_capture_messages[s_capture_message_index];
        slot->stream = capture;
        slot->size = block_size;
        slot->offset = block_offset;
        slot->buffer_l = block_l;
        slot->buffer_r = block_r;
        OS_SendMessage(&s_capture_queue, slot, 0);
        s_capture_message_index = s_capture_message_index + 1;
        if (s_capture_message_index >= 8)
            s_capture_message_index = 0;
    } else {
        DC_InvalidateRange((void*)block_l, block_size);
        DC_InvalidateRange((void*)block_r, block_size);
        capture->callback(block_l, block_r, block_size, capture->format, capture->callback_arg);
    }
    capture->block_index++;
    if (capture->block_index >= capture->num_blocks)
        capture->block_index = 0;
}

extern "C" void capture_thread_main(void* arg)
{
    struct CaptureMessage* r;
    void* out;
    for (;;) {
        OS_ReceiveMessage(&s_capture_queue, &out, 1);
        r = (struct CaptureMessage*)out;
        DC_InvalidateRange((void*)r->buffer_l, r->size);
        DC_InvalidateRange((void*)r->buffer_r, r->size);
        r->stream->callback(r->buffer_l, r->buffer_r, r->size, r->stream->format, r->stream->callback_arg);
    }
}

extern "C" void sound_stream_unlock_channels(struct SoundStream* o)
{
    if (o->channel_mask == 0) {
        return;
    }
    NNS_SndUnlockChannel(o->channel_mask);
    o->channel_mask = 0;
    o->chan_count = 0;
}

void SoundStream::start_channel_timer()
{
    SND_StartTimer(channel_mask, 0, 1 << alarm, 0);
    flags |= SND_STREAM_FLAG_TIMER_ON;
}

extern "C" void sound_stream_stop(struct SoundStream* o)
{
    if ((o->flags << 31) >> 31) {
        sound_stream_stop_and_release(o);
    }
}

extern "C" void sound_stream_begin_sleep(struct SoundStream* cursor)
{
    if (!((cursor->flags << 30) >> 31))
        return;
    SND_StopTimer(cursor->channel_mask, 0, 1 << cursor->alarm, 0);
    u32 x = SND_GetCurrentCommandTag();
    SND_FlushCommand(1);
    SND_WaitForCommandProc(x);
}

extern "C" void sound_stream_end_sleep(struct SoundStream* c)
{
    if (((c->flags << 30) >> 31) == 0)
        return;
    while (c->block_index != 0) {
        OSIntrMode saved = OS_DisableInterrupts();
        c->advance_block((void*)1);
        OS_RestoreInterrupts(saved);
    }
    SND_StartTimer(c->channel_mask, 0, 1 << c->alarm, 0);
}

extern "C" void sound_stream_set_volume(struct SoundStream* c, int volume)
{
    unsigned char idx;
    int i = 0;
    c->volume = volume;
    if (c->chan_count > 0) {
        do {
            idx = c->chans[i];
            int r = SND_CalcChannelVolume(c->volume + s_stream_channel_info[idx].volume_offset);
            SND_SetChannelVolume(1 << idx, r & 0xff, r >> 8);
            i++;
        } while (i < c->chan_count);
    }
}

extern "C" void sound_stream_stop_and_release(struct SoundStream* obj)
{
    if ((obj->flags << 0x1e) >> 0x1f) {
        u32 cursor;
        int* flags = &obj->flags;
        SND_StopTimer(obj->channel_mask, 0, 1 << obj->alarm, 0);
        *flags &= ~SND_STREAM_FLAG_TIMER_ON;
        cursor = SND_GetCurrentCommandTag();
        SND_FlushCommand(1);
        SND_WaitForCommandProc(cursor);
    }
    sound_stream_release(obj);
}

extern "C" void sound_stream_release(struct SoundStream* c)
{
    NNS_SndFreeAlarm(c->alarm);
    NNS_FndRemoveListObject(&s_sound_stream_list, c);
    c->flags &= ~1;
    c->flags &= ~2;
}

void SoundStream::advance_block(void* arg)
{
    int i;
    int q = (u32)this->bufSize / (u32)this->block_count;
    int scaled = q * this->block_index;
    for (i = 0; i < this->chan_count; i++) {
        int buffer_addr = s_stream_channel_info[this->chans[i]].buffer_addr;
        s_stream_block_addresses[i] = buffer_addr + scaled;
    }

    this->callback(arg, this->chan_count, s_stream_block_addresses, q, this->cb_arg0, this->cb_arg1);
    this->block_index++;
    if (this->block_index >= this->block_count) {
        this->block_index = 0;
    }
}

extern "C" void NNSi_SndPlayerInit(void)
{
    int i;
    NNS_FndInitList(&s_prio_list, 0x14);
    NNS_FndInitList(&s_free_list, 0x14);
    for (i = 0; i < 16; i++) {
        s_seq_player[i].status = 0;
        s_seq_player[i].player_no = (unsigned char)i;
        NNS_FndAppendListObject(&s_free_list, &s_seq_player[i]);
    }
    for (i = 0; i < 32; i++) {
        NNS_FndInitList(&s_player[i].m_lists[0], SND_NODE_LINK_OFFSET);
        NNS_FndInitList(&s_player[i].m_lists[1], 0);
        s_player[i].m_playable_seq_count = 1;
    }
}

extern "C" void NNSi_SndPlayerMain(void)
{
    NNSSndSeqPlayer* node;
    NNSSndSeqPlayer* next;
    unsigned int bit_mask;
    int v;

    bit_mask = SND_GetPlayerStatus();
    node = (NNSSndSeqPlayer*)NNS_FndGetNextListObject(&s_prio_list, 0);
    if (node == 0) {
        return;
    }
    do {
        next = (NNSSndSeqPlayer*)NNS_FndGetNextListObject(&s_prio_list, node);
        if (node->startFlag == 0) {
            if (SND_IsFinishedCommandTag(node->commandTag)) {
                node->startFlag = 1;
            }
        }
        if (node->startFlag != 0 && (bit_mask & (1 << node->player_no)) == 0) {
            shutdown_player(node);
        } else {
            int t1, t2, t3;
            NNSi_SndFaderUpdate(&node->fader);
            t1 = SNDi_DecibelTable[node->extVolume];
            t2 = SNDi_DecibelTable[node->initVolume];
            t3 = SNDi_DecibelTable[NNSi_SndFaderGet(&node->fader) >> 8];
            v = t3 + (t2 + t1);
            if (v < -0x2d3) {
                v = -SND_DECIBEL_FLOOR;
            } else if (v > 0) {
                v = 0;
            }
            if (v != node->volume) {
                SND_SetPlayerVolume(node->player_no, v);
                node->volume = v;
            }
            if (node->status == 2) {
                if (NNSi_SndFaderIsFinished(&node->fader)) {
                    force_stop_seq(node);
                }
            }
        }
        node = next;
    } while (next != 0);
}

void Audio::SeqPlayer::set_playable_seq_count(int index, int count)
{
    s_player[index].m_playable_seq_count = (unsigned short)count;
}

extern "C" int NNS_SndPlayerCreateHeap(int player_no, struct SndHeap* heap, u32 size)
{
    NNSSndPlayerHeap* heap_block;
    struct SndHeap* seq_heap;
    heap_block = (NNSSndPlayerHeap*)NNS_SndHeapAlloc(
            heap, size + sizeof(NNSSndPlayerHeap), player_heap_dispose_callback, 0, 0
    );
    if (!heap_block)
        return 0;
    heap_block->player = 0;
    heap_block->player_index = player_no;
    heap_block->heap = 0;
    seq_heap = NNS_SndHeapCreate((u32)(heap_block + 1), size);
    if (!seq_heap)
        return 0;
    heap_block->heap = seq_heap;
    NNS_FndAppendListObject(&s_player[player_no].m_lists[1], heap_block);
    return 1;
}

extern "C" void NNS_SndPlayerStopSeq(NNSSndHandle* handle, int fade)
{
    NNSi_SndPlayerStopSeq(handle->player, fade);
}

extern "C" void NNS_SndPlayerStopSeqByPlayerNo(int idx, int fade)
{
    int i;
    NNSSndSeqPlayer* cursor = s_seq_player;
    SoundPlaybackRecord* player = &s_player[idx];
    for (i = 0; i < 16; i++, cursor++) {
        if (cursor->status != 0 && cursor->player == player) {
            NNSi_SndPlayerStopSeq(cursor, fade);
        }
    }
}

extern "C" void NNS_SndPlayerPauseByPlayerNo(int idx, int val)
{
    NNSSndSeqPlayer* cur;
    NNSSndSeqPlayer* next;
    NNSFndList* list = &s_player[idx].m_lists[0];
    cur = (NNSSndSeqPlayer*)NNS_FndGetNextListObject(list, 0);
    if (cur == 0)
        return;
    do {
        next = (NNSSndSeqPlayer*)NNS_FndGetNextListObject(list, cur);
        NNSi_SndPlayerPause(cur, val);
        cur = next;
    } while (cur != 0);
}

extern "C" void NNS_SndHandleInit(NNSSndHandle* handle)
{
    handle->player = 0;
}

extern "C" void NNS_SndHandleReleaseSeq(NNSSndHandle* handle)
{
    NNSSndSeqPlayer* player = handle->player;
    if (player != 0) {
        player->handle = 0;
        handle->player = 0;
    }
}

extern "C" void NNS_SndPlayerSetVolume(NNSSndHandle* handle, int volume)
{
    NNSSndSeqPlayer* player = handle->player;
    if (player)
        player->extVolume = (u8)volume;
}

extern "C" void NNS_SndPlayerSetInitialVolume(NNSSndHandle* handle, int volume)
{
    NNSSndSeqPlayer* player = handle->player;
    if (player)
        player->initVolume = (u8)volume;
}

extern "C" void NNS_SndPlayerMoveVolume(NNSSndHandle* handle, int targetVolume, int frames)
{
    NNSSndSeqPlayer* player = handle->player;
    if (player == 0)
        return;
    if (player->status == 2)
        return;
    NNSi_SndFaderSet(&player->fader, targetVolume << 8, frames);
}

extern "C" void NNS_SndPlayerSetChannelPriority(NNSSndHandle* handle, int priority)
{
    NNSSndSeqPlayer* player = handle->player;
    if (player)
        SND_SetPlayerChannelPriority(player->player_no, priority);
}

extern "C" void NNS_SndPlayerSetTrackMute(NNSSndHandle* handle, int track_bit_mask, int flag)
{
    NNSSndSeqPlayer* player = handle->player;
    if (player)
        SND_SetTrackMute(player->player_no, track_bit_mask, flag);
}

extern "C" void NNS_SndPlayerSetTrackVolume(NNSSndHandle* handle, int track_bit_mask, int volume)
{
    NNSSndSeqPlayer* player = handle->player;
    if (player == 0)
        return;
    SND_SetTrackVolume(player->player_no, track_bit_mask, SNDi_DecibelTable[volume]);
}

extern "C" void NNS_SndPlayerSetTrackPitch(NNSSndHandle* handle, int track_bit_mask, int pitch)
{
    NNSSndSeqPlayer* player = handle->player;
    if (player)
        SND_SetTrackPitch(player->player_no, track_bit_mask, pitch);
}

extern "C" void NNS_SndPlayerSetTrackPan(NNSSndHandle* handle, int track_bit_mask, int pan)
{
    NNSSndSeqPlayer* player = handle->player;
    if (player)
        SND_SetTrackPan(player->player_no, track_bit_mask, pan);
}

extern "C" void NNS_SndPlayerSetTrackModDepth(NNSSndHandle* handle, int track_bit_mask, int depth)
{
    NNSSndSeqPlayer* player = handle->player;
    if (player)
        SND_SetTrackModDepth(player->player_no, track_bit_mask, depth);
}

extern "C" void NNS_SndPlayerSetTrackModSpeed(NNSSndHandle* handle, int track_bit_mask, int speed)
{
    NNSSndSeqPlayer* player = handle->player;
    if (player)
        SND_SetTrackModSpeed(player->player_no, track_bit_mask, speed);
}

extern "C" void NNS_SndPlayerSetTempoRatio(NNSSndHandle* handle, int ratio)
{
    NNSSndSeqPlayer* player = handle->player;
    if (player)
        SND_SetPlayerTempoRatio(player->player_no, ratio);
}

extern "C" void NNS_SndPlayerSetSeqNo(NNSSndHandle* handle, int seqNo)
{
    NNSSndSeqPlayer* cursor = handle->player;
    if (cursor != 0) {
        cursor->seqType = 1;
        cursor = handle->player;
        cursor->seqNo = seqNo;
    }
}

extern "C" void NNS_SndPlayerSetSeqArcNo(NNSSndHandle* handle, int seqArcNo, int index)
{
    if (handle->player == 0)
        return;
    handle->player->seqType = 2;
    handle->player->seqNo = seqArcNo;
    handle->player->seq_arc_index = index;
}

extern "C" NNSSndSeqPlayer* NNSi_SndPlayerAllocSeqPlayer(NNSSndHandle* handle, int player_idx, int prio)
{
    SoundPlaybackRecord* record = &s_player[player_idx];
    NNSSndSeqPlayer* player;
    if (handle->player != 0)
        NNS_SndHandleReleaseSeq(handle);
    if (record->m_lists[0].numObjects >= record->m_playable_seq_count) {
        NNSSndSeqPlayer* oldest = (NNSSndSeqPlayer*)NNS_FndGetNextListObject(&record->m_lists[0], 0);
        if (oldest == 0)
            return 0;
        if (prio < oldest->prio)
            return 0;
        force_stop_seq(oldest);
    }
    player = alloc_seq_player(prio);
    if (player == 0)
        return 0;
    insert_player_list(&record->m_lists[0], player);
    player->handle = handle;
    handle->player = player;
    return player;
}

extern "C" void NNSi_SndPlayerFreeSeqPlayer(NNSSndSeqPlayer* player)
{
    shutdown_player(player);
}

extern "C" int NNSi_SndPlayerStartSeq(
        NNSSndSeqPlayer* player, const void* seq_data, u32 seq_offset, struct SNDBankData* bank
)
{
    SND_StartSeq(player->player_no, seq_data, seq_offset, bank);
    init_player(player);
    player->commandTag = SND_GetCurrentCommandTag();
    player->status = 1;
    return 1;
}

extern "C" void NNSi_SndPlayerStopSeq(NNSSndSeqPlayer* player, int fade_frames)
{
    if (player == 0)
        return;
    if (player->status == 0)
        return;
    if (fade_frames == 0) {
        force_stop_seq(player);
        return;
    }
    NNSi_SndFaderSet(&player->fader, 0, fade_frames);
    set_player_priority(player, 0);
    player->status = 2;
}

extern "C" void NNSi_SndPlayerPause(NNSSndSeqPlayer* player, int flag)
{
    if (player == 0)
        return;
    if (flag == player->pauseFlag)
        return;
    SND_PauseSeq(player->player_no, flag);
    player->pauseFlag = (unsigned char)flag;
}

extern "C" struct SndHeap* NNSi_SndPlayerAllocHeap(int player_no, NNSSndSeqPlayer* player)
{
    SoundPlaybackRecord* record = &s_player[player_no];
    NNSSndPlayerHeap* heap_block = (NNSSndPlayerHeap*)NNS_FndGetNextListObject(&record->m_lists[1], 0);
    if (heap_block == 0)
        return 0;
    NNS_FndRemoveListObject(&record->m_lists[1], heap_block);
    heap_block->player = player;
    player->heap = heap_block;
    return heap_block->heap;
}

extern "C" void init_player(NNSSndSeqPlayer* player)
{
    player->pauseFlag = 0;
    player->startFlag = 0;
    player->seqType = 0;
    player->volume = 0;
    player->initVolume = 0x7f;
    player->extVolume = 0x7f;
    NNSi_SndFaderInit(&player->fader);
    NNSi_SndFaderSet(&player->fader, 0x7f00, 1);
}

extern "C" void insert_player_list(NNSFndList* list, NNSSndSeqPlayer* player)
{
    NNSSndSeqPlayer* cur;
    cur = (NNSSndSeqPlayer*)NNS_FndGetNextListObject(list, 0);
    if (cur != 0) {
        for (;;) {
            if (player->prio < cur->prio)
                break;
            cur = (NNSSndSeqPlayer*)NNS_FndGetNextListObject(list, cur);
            if (cur == 0)
                break;
        }
    }
    NNS_FndInsertListObject(list, cur, player);
    player->player = list;
}

extern "C" void insert_prio_list(NNSSndSeqPlayer* self)
{
    NNSSndSeqPlayer* cur;
    cur = (NNSSndSeqPlayer*)(NNS_FndGetNextListObject(&s_prio_list, 0));
    if (cur != 0) {
        for (;;) {
            if (self->prio < cur->prio)
                break;
            cur = (NNSSndSeqPlayer*)(NNS_FndGetNextListObject(&s_prio_list, cur));
            if (cur == 0)
                break;
        }
    }
    NNS_FndInsertListObject(&s_prio_list, cur, self);
}

extern "C" void force_stop_seq(NNSSndSeqPlayer* player)
{
    SND_StopSeq(player->player_no);
    shutdown_player(player);
}

extern "C" NNSSndSeqPlayer* alloc_seq_player(int prio)
{
    NNSSndSeqPlayer* player = (NNSSndSeqPlayer*)NNS_FndGetNextListObject(&s_free_list, 0);
    if (player == 0) {
        player = (NNSSndSeqPlayer*)NNS_FndGetNextListObject(&s_prio_list, 0);
        if (prio < player->prio) {
            return 0;
        }
        force_stop_seq(player);
    }
    NNS_FndRemoveListObject(&s_free_list, player);
    player->prio = prio;
    insert_prio_list(player);
    return player;
}

extern "C" void shutdown_player(NNSSndSeqPlayer* obj)
{
    NNSSndHandle* handle = obj->handle;
    if (handle != 0) {
        handle->player = 0;
        obj->handle = 0;
    }
    SoundPlaybackRecord* player = (SoundPlaybackRecord*)obj->player;
    NNS_FndRemoveListObject(&player->m_lists[0], obj);
    obj->player = 0;
    if (obj->heap != 0) {
        NNS_FndAppendListObject(&player->m_lists[1], obj->heap);
        ((NNSSndPlayerHeap*)obj->heap)->player = 0;
        obj->heap = 0;
    }
    NNS_FndRemoveListObject(&s_prio_list, obj);
    NNS_FndAppendListObject(&s_free_list, obj);
    obj->status = 0;
}

extern "C" void player_heap_dispose_callback(void* mem, u32 size, u32 arc, u32 sound_file_id)
{
    NNSSndPlayerHeap* ph = (NNSSndPlayerHeap*)mem;
    struct SndHeap* heap = ph->heap;
    if (heap == 0)
        return;
    NNS_SndHeapDestroy(heap);
    NNSSndSeqPlayer* q = ph->player;
    if (q != 0) {
        q->heap = 0;
        return;
    }
    int idx = ph->player_index;
    NNS_FndRemoveListObject(&s_player[idx].m_lists[1], ph);
}

extern "C" void set_player_priority(NNSSndSeqPlayer* player, int prio)
{
    NNSFndList* list = (NNSFndList*)player->player;
    if (list != 0) {
        NNS_FndRemoveListObject(list, player);
        player->player = 0;
    }
    NNS_FndRemoveListObject(&s_prio_list, player);
    player->prio = (unsigned char)prio;
    if (list != 0) {
        insert_player_list(list, player);
    }
    insert_prio_list(player);
}

extern "C" void NNSi_SndInitResourceMgr(void)
{
    s_channel_lock = 0;
    s_capture_lock = 0;
    s_alarm_lock = 0;
}

extern "C" int NNS_SndLockChannel(unsigned int a)
{
    if (a == 0)
        return 1;
    if (a & s_channel_lock)
        return 0;
    SND_LockChannel(a, 0);
    s_channel_lock |= a;
    return 1;
}

extern "C" void NNS_SndUnlockChannel(unsigned int bit_mask)
{
    if (bit_mask == 0)
        return;
    SND_UnlockChannel(bit_mask, 0);
    s_channel_lock &= ~bit_mask;
}

extern "C" int NNS_SndLockCapture(unsigned int bit_mask)
{
    if (bit_mask & s_capture_lock)
        return 0;
    s_capture_lock = s_capture_lock | bit_mask;
    return 1;
}

extern "C" void NNS_SndUnlockCapture(int bit_mask)
{
    s_capture_lock &= ~bit_mask;
}

extern "C" int NNS_SndAllocAlarm(void)
{
    int i;
    int bit_mask = 1;
    unsigned int v = s_alarm_lock;
    for (i = 0; i < 8; i++) {
        if ((v & bit_mask) == 0) {
            s_alarm_lock |= bit_mask;
            return i;
        }
        bit_mask <<= 1;
    }
    return -1;
}

extern "C" int NNS_SndFreeAlarm(unsigned int bit)
{
    return s_alarm_lock &= ~(1 << bit);
}

extern "C" void NNS_SndInit(void)
{
    if (s_sound_library_initialized != 0)
        return;
    s_sound_library_initialized = 1;
    SND_Init();
    NNSi_SndInitResourceMgr();
    NNSi_SndCaptureInit();
    NNSi_SndPlayerInit();
}

extern "C" void NNS_SndMain(void)
{
    while (SND_RecvCommandReply(0) != 0)
        ;
    NNSi_SndPlayerMain();
    NNSi_SndCaptureMain();
    stream_players_update();
    SND_FlushCommand(0);
}

extern "C" void begin_sleep(void)
{
    u32 cursor;
    stream_players_begin_sleep();
    NNSi_SndCaptureBeginSleep();
    SND_StopTimer(0, 0, 0, 0);
    cursor = SND_GetCurrentCommandTag();
    SND_FlushCommand(1);
    SND_WaitForCommandProc(cursor);
}

extern "C" void sound_engine_end_sleep(void)
{
    NNSi_SndCaptureEndSleep();
    stream_players_end_sleep();
}

extern "C" int is_valid_archive_binary(void* cursor)
{
    if (((struct NitroFileHeader*)cursor)->magic != 0x4352414e)
        return 0;
    if (((struct NitroFileHeader*)cursor)->byte_order != 0xfffe)
        return 0;
    return ((struct NitroFileHeader*)cursor)->version == 0x100;
}

extern "C" int NNS_FndMountArchive(struct ArchiveHandle* self, char* name, char* cursor)
{
    char* fatb;
    char* fntb;
    char* fimg;
    int i;
    char* cur;
    int n;
    char* fimg_off;

    fatb = 0;
    fntb = 0;
    fimg = 0;

    if (is_valid_archive_binary(cursor) == 0)
        return 0;

    cur = cursor + ((struct NitroFileHeader*)cursor)->headerSize;
    n = ((struct NitroFileHeader*)cursor)->num_blocks;
    i = 0;
    if (n > 0) {
        do {
            NitroBlockHeader* heap_block = (NitroBlockHeader*)cur;
            unsigned int m = heap_block->kind;
            switch (m) {
                case SND_FOURCC_FATB:
                    fatb = cur;
                    break;
                case SND_FOURCC_FNTB:
                    fntb = cur;
                    break;
                case SND_FOURCC_FIMG:
                    fimg = cur;
                    break;
            }
            cur += heap_block->size;
            i++;
        } while (i < n);
    }

    FS_InitArchive(&self->arc);
    self->narc = cursor;
    self->fat = (NarcFatBlock*)fatb;
    fimg_off = fimg + 8;
    self->file_image = (unsigned char*)fimg_off;

    if (FS_RegisterArchiveName(&self->arc, name, strlen(name)) == 0)
        return 0;

    NitroBlockHeader* fat_header = (NitroBlockHeader*)fatb;
    NitroBlockHeader* fnt_header = (NitroBlockHeader*)fntb;
    if (FS_LoadArchive(
                &self->arc,
                (u32)fimg_off,
                (u32)(fatb + 0xc) - (u32)fimg_off,
                fat_header->size - 0xc,
                (u32)(fntb + 8) - (u32)fimg_off,
                fnt_header->size - 8,
                0,
                0
        ))
        return 1;

    FS_ReleaseArchiveName(&self->arc);
    return 0;
}

extern "C" int NNS_FndUnmountArchive(struct ArchiveHandle* self)
{
    if (!FS_UnloadArchive(&self->arc))
        return 0;
    FS_ReleaseArchiveName(&self->arc);
    return 1;
}

extern "C" unsigned char* NNS_FndGetArchiveFileByIndex(struct ArchiveHandle* o, unsigned int i)
{
    unsigned char* r = 0;
    if (i < o->fat->file_count) {
        r = o->file_image + o->fat->files[i].start;
    }
    return r;
}

extern "C" int NNS_FndOpenArchiveFileByIndex(FSFile* file, struct ArchiveHandle* archive, u32 idx)
{
    int r = 0;
    if (idx < archive->fat->file_count) {
        FSFileID id;
        id.arc = &archive->arc;
        id.file_id = idx;
        r = FS_OpenFileFast(file, id);
    }
    return r;
}
