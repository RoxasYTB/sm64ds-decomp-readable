#include "base_types.h"
#include "audio/sound_player.h"
#include "engine/watchdog/hang_detector.h"
#include "engine/heap/memory_api.h"
#include "engine/math/approach.h"
#include "nnsys/snd/nns_sound_player.h"
#include "audio/sound_3d_position.h"
#include "game/player/player_actor.h"
#include "audio/sound_ids.h"
#include "audio/audio_capture_effect.h"

#define SOUND_SCREEN_PAN_MIN  0x1a
#define SOUND_SCREEN_PAN_MAX  0x66
#define SOUND_SCREEN_PAN_SPAN 0x4c
#define SOUND_PLAYER_LAST     0x1f
#define SOUND_SUB_VOLUME_MASK 0xff

#define SOUND_HEAP_SIZE        0x100000
#define SOUND_VOLUME_MAX_Q12   0x7f000
#define SOUND_VOLUME_RAMP_DUCK 0xc999
#define SOUND_ALL_TRACKS       0xffff
#define SOUND_PAN_CENTER       0x40
#define TRACK_PARAM_VOLUME 0x1
#define TRACK_PARAM_PITCH  0x2
#define TRACK_PARAM_PAN    0x4
#define NUM_PLAYER_SEQ_LIMITS        10
#define NUM_PLAYERS_STOPPED_ON_PAUSE 11
#define SND_REG_NUM_ENTRIES 64
#define SND_REG_NUM_BUCKETS 16
#define SND_REG_BUCKET_MASK 0xf
#define SND_SUBLEVEL_CASTLE_1F     2
#define SND_SUBLEVEL_CASTLE_B1     4
#define SND_SUBLEVEL_CASTLE_2F     5
#define SND_SUBLEVEL_KAIZOKU_IRIE  8
#define SND_SUBLEVEL_KAIZOKU_SHIP  9
#define SND_SUBLEVEL_TERESA_HOUSE  0xc
#define SND_SUBLEVEL_CAVE          0xd
#define SND_SUBLEVEL_WATER_LAND    0x12
#define SND_SUBLEVEL_WATER_CITY    0x15
#define SND_SUBLEVEL_PLAYROOM      0x32

struct SndHeap;
typedef void (*SndHeapDisposeCallback)(void* mem, u32 size, u32 arc, u32 sound_file_id);

extern "C" int NNS_SndArcPlayerStartSeqArc(void* handle, u32 seq_arc_no, int index);
extern "C" int NNS_SndArcPlayerStartSeqArcEx(
        NNSSndHandle* handle, int player_no, int bank_no, int player_prio, int seq_arc_no, int index
);
extern "C" u32 NNS_SndHeapGetFreeSize(struct SndHeap* heap);
extern "C" void NNS_SndHeapLoadState(struct SndHeap* heap, int level);
extern "C" void*
NNS_SndHeapAlloc(struct SndHeap* heap, u32 size, SndHeapDisposeCallback callback, u32 arc, u32 sound_file_id);
extern "C" int link_is_not_host(void);
extern "C" s32 NNS_SndHeapSaveState(struct SndHeap* heap);
extern "C" int link_check_file_result(int arg);
extern "C" void NNS_SndPlayerStopSeqByPlayerNo(int player_no, int fade_frames);
extern "C" void NNS_SndPlayerPauseByPlayerNo(int player_no, int fade_frames);
extern "C" void NNS_SndPlayerStopSeq(NNSSndHandle* handle, int fade);
struct NNSSndArc;
extern "C" void NNS_SndHandleInit(NNSSndHandle* handle);
extern "C" void NNS_SndInit(void);
extern "C" struct SndHeap* NNS_SndHeapCreate(u32 addr, u32 size);
extern "C" void NNS_SndArcInit(NNSSndArc* arc, const char* path, struct SndHeap* heap, int load_symbols);
extern "C" int NNS_SndArcPlayerSetup(struct SndHeap* heap);
extern "C" void capture_thread_start(int arg);
extern "C" {
extern void capture_effect_start(void* buffer, int size, int mode);
}

extern "C" int NNS_SndArcLoadGroup(unsigned int id, struct SndHeap* heap);
extern "C" int NNS_SndArcPlayerStartSeq(void* handle, unsigned int seqNo);
extern "C" {
extern void music_track_fades_reset(void);
extern void music_track_fades_set_mode(NNSSndHandle* handle, int v);
extern void music_track_fades_fade_to_mode(void* p, int s);
}

extern void music_track_fades_update(NNSSndHandle* p);
extern "C" void NNS_SndMain(void);
extern "C" void* NNS_SndArcGetSeqArcParam(int seq_arc_no, int index);
extern void capture_effect_set_kind(int self);
extern "C" void sound_engine_end_sleep(void);
extern "C" void begin_sleep(void);

extern void move_volume_unless_muted(NNSSndHandle* handle, int vol, int mode);
extern int load_sound_group(void* a, struct SndHeap* heap);
extern void sound_init_archive(void);
extern int compute_music_track_mode(void);
extern void update_music_volume(void);
extern void set_track_params(NNSSndHandle* handle, int flags, int volume, int pitch, int pan);
extern void
play_sound_with_track_params(int seq_arc_no, int index, int flags, int volume, int pitch, int pan);
extern int screen_x_to_pan(int a);
extern void sound_apply_position(NNSSndHandle* handle, int type, int code, const FxVec3* arg);
extern int sound_start_seq(NNSSndHandle* handle, int seq_no);
extern void stop_players_for_pause(void);
extern void reset_music_volumes(void);
struct SndRegTable;
struct SndRegEntry;
extern void snd_reg_table_sweep(void* base);
extern void* snd_reg_table_find(SndRegTable* table, int id);
extern void snd_reg_table_link(SndRegTable* table, SndRegEntry* n);
extern int snd_reg_table_unlink(char* table, char* n);
extern int player_play_sound_effect(NNSSndHandle* handle, int seqArcNo, int index);
extern int sound_play_if_not_active(int reg_id, int seq_arc_no, int index, short fade_frames);

static signed char s_saved_music_volume = -1;
static signed char s_saved_sub_volume = -1;

static signed char s_current_bank = -1;

static signed char s_music_volume_target = 0x7f;

int g_sub_sound_id = -1;

int g_music_track_mode_override = -1;

static int s_music_track_mode = -1;

static int s_layer1_music = -1;
static int s_layer2_music = -1;
static int s_layer3_music = -1;

static signed char s_sub_volume_target;

unsigned char g_sound_muted;

static unsigned char s_player_voice_group;

static unsigned char s_loaded_group;

unsigned char g_sound_initialized;

static int s_heap_state_before_voices;
static int s_heap_state_after_voices;
static int s_teresa_house_ambience;
int g_music_volume;
static int s_volume_ramp_step;

static struct SndHeap* s_snd_heap;

int g_sub_volume;

static NNSSndHandle s_music_handle;
static NNSSndHandle s_sound_effect_handle;

static int s_heap_state_after_base_group;

int g_current_music_id;

static NNSSndHandle s_sub_handle;

static char s_snd_arc[0x88];

extern int g_capture_effect_buffer;
extern unsigned char g_local_player_id;
extern signed char g_current_sublevel;
extern daPly_c* g_players[];
extern signed char g_current_area_id;
extern const unsigned char s_voice_bank_offsets[8] = {
    0, 64, 128, 192, 192, 0, 0, 0,
};

extern const u8 s_players_stopped_on_pause[12] = {
    2, 3, 4, 5, 6, 7, 8, 9, 10, 17, 15, 0,
};

typedef struct {
    int player_id;
    int max_seq;
} sound_player_default;

static sound_player_default s_player_seq_limits[NUM_PLAYER_SEQ_LIMITS] = {
    { 9, 6 }, { 10, 3 }, { 15, 1 }, { 17, 5 }, { 18, 1 }, { 19, 1 }, { 28, 1 }, { 13, 3 }, { 2, 2 }, { 3, 1 },
};

typedef struct SndRegEntry {
    int id;
    short fade_frames;
    unsigned char in_use;
    unsigned char pad_byte_07[1];
    NNSSndHandle handle;
    struct SndRegEntry* prev;
    struct SndRegEntry* next;

    void start_sound(int reg_id, int seq_arc_no, int index, short fade_frames);
    void start_sound_at(int reg_id, int seq_arc_no, int index, const FxVec3* pos, short fade_frames);
    void
    start_sound_at_ex(int reg_id, int seq_arc_no, int index, const FxVec3* pos, int scale, short fade_frames);
    int stop_sound();
} SndRegEntry;

void snd_reg_table_clear(void* vc);

typedef struct SndRegTable {
    int counter;
    unsigned char cursor;
    unsigned char pad5[3];
    SndRegEntry entries[SND_REG_NUM_ENTRIES];
    SndRegEntry* buckets[SND_REG_NUM_BUCKETS];

    int add_sound_at(int seq_arc_no, int index, const FxVec3* pos, short fade_frames);
    int add_sound(int seq_arc_no, int index, short fade_frames);
    void init_handles();
    int add_sound_at_ex(int seq_arc_no, int index, const FxVec3* pos, int scale, short fade_frames);

    SndRegTable()
    {
        snd_reg_table_clear(this);
    }
} SndRegTable;

SndRegTable g_sound_registry;

void move_volume_unless_muted(NNSSndHandle* handle, int b, int c)
{
    if (g_sound_muted != 0) {
        c = b = 0;
    }
    NNS_SndPlayerMoveVolume(handle, b, c);
}

int load_sound_group(void* a, struct SndHeap* heap)
{
    int s = watchdog_suspend(&g_watchdog);
    int r = NNS_SndArcLoadGroup((u32)a, heap);
    watchdog_reset_base(&g_watchdog);
    watchdog_set_suspended(&g_watchdog, s);
    return r;
}

void init_sound(void)
{
    ((void (*)(int))sound_init_archive)(0);
}

void sound_init_archive(void)
{
    const char* path;
    NNS_SndInit();
    s_snd_heap = NNS_SndHeapCreate((u32)Memory::allocate(SOUND_HEAP_SIZE), SOUND_HEAP_SIZE);
    path = "/data/sound_data.sdat";
    watchdog_reset_base(&g_watchdog);
    NNS_SndArcInit((NNSSndArc*)&s_snd_arc, path, s_snd_heap, 0);
    watchdog_reset_base(&g_watchdog);
    NNS_SndArcPlayerSetup(link_is_not_host() == 0 ? s_snd_heap : 0);
    if (link_is_not_host() == 0) {
        watchdog_reset_base(&g_watchdog);
        load_sound_group((void*)1, s_snd_heap);
        watchdog_reset_base(&g_watchdog);
    }
    NNS_SndHandleInit(&s_music_handle);
    NNS_SndHandleInit(&s_sub_handle);
    NNS_SndHandleInit(&s_sound_effect_handle);
    g_sound_registry.init_handles();
    sound2_init(&s_snd_arc);
    capture_thread_start(2);
    capture_effect_start(&g_capture_effect_buffer, 0x1000, CAPTURE_EFFECT_NONE);
    g_sound_initialized = 1;
}

extern "C" void sound_update(void)
{
    if (g_sound_initialized == 0)
        return;
    update_music_volume();
    if (g_sub_sound_id >= 0) {
        approach_linear(g_sub_volume, s_sub_volume_target << 0xc, s_volume_ramp_step);
        move_volume_unless_muted(&s_sub_handle, g_sub_volume >> 0xc, 0);
        if (g_sub_volume == 0) {
            g_sub_sound_id = -1;
            NNS_SndPlayerStopSeq(&s_sub_handle, 0);
        }
    }
    int s = compute_music_track_mode();
    if (s >= 0) {
        music_track_fades_fade_to_mode(&s_music_handle, s);
    }
    music_track_fades_update(&s_music_handle);
    NNS_SndMain();
    snd_reg_table_sweep(&g_sound_registry);
}

namespace Audio {
void load_and_set_music_layer1(int j)
{
    s_music_track_mode = -1;
    g_music_track_mode_override = -1;
    s_teresa_house_ambience = 0;
    if (j < 0) {
        NNS_SndPlayerStopSeq(&s_music_handle, 0);
    } else {
        if (!(g_sub_sound_id >= 0 && g_current_music_id >= 0 && s_layer1_music == j))
            sound_start_seq(&s_music_handle, j);
        move_volume_unless_muted(&s_music_handle, SOUND_VOLUME_MAX, 0);
        NNS_SndPlayerStopSeq(&s_sub_handle, 0);
    }
    g_current_music_id = j;
    s_layer1_music = j;
    reset_music_volumes();
}
}

int compute_music_track_mode(void)
{
    daPly_c* player = g_players[g_local_player_id];
    int state;
    int flag;
    int result;

    if (player == 0)
        return -1;
    flag = (player->m_is_underwater != 0);
    state = g_current_sublevel;
    result = -1;
    if (state == SND_SUBLEVEL_KAIZOKU_IRIE) {
        result = g_music_track_mode_override;
        if (result < 0) {
            if (flag)
                result = MUSIC_TRACK_MODE_WATER_BASE;
            else
                result = MUSIC_TRACK_MODE_WATER_SILENT;
        }
    } else if (state == SND_SUBLEVEL_KAIZOKU_SHIP) {
        result = flag ? MUSIC_TRACK_MODE_WATER_SILENT : MUSIC_TRACK_MODE_WATER_FULL;
    } else if (state == SND_SUBLEVEL_WATER_LAND) {
        if (g_current_area_id == 0)
            result = MUSIC_TRACK_MODE_WATER_SILENT;
        else
            result = flag ? MUSIC_TRACK_MODE_WATER_BASE : MUSIC_TRACK_MODE_WATER_FULL;
    } else if (state == SND_SUBLEVEL_TERESA_HOUSE) {
        if (g_current_area_id == 0)
            s_teresa_house_ambience = sound_play_if_not_active(
                    s_teresa_house_ambience, NCS_SEQARC_SCENE, NCS_SE_SCL_TELESA, 0
            );
        result = (g_current_area_id == 0) ? MUSIC_TRACK_MODE_OBAKE_OFF : MUSIC_TRACK_MODE_OBAKE_ON;
    } else if (state == SND_SUBLEVEL_CAVE) {
        result = (player->m_pos.y < -FX32_CONST(450)) ? MUSIC_TRACK_MODE_DUNGEON_ALT
                                                      : MUSIC_TRACK_MODE_DUNGEON_MAIN;
    } else if (state == SND_SUBLEVEL_WATER_CITY) {
        result = (player->m_pos.y < 0) ? MUSIC_TRACK_MODE_DUNGEON_ALT : MUSIC_TRACK_MODE_DUNGEON_MAIN;
    }
    if (result >= 0 && result != s_music_track_mode) {
        s_music_track_mode = result;
        return result;
    }
    return -1;
}

namespace Audio {
void stop_loaded_music_layer1(unsigned int arg)
{
    g_current_music_id = ~0u;
    NNS_SndPlayerStopSeq(&s_music_handle, arg);
}

void pause_music(void)
{
    int state = g_current_sublevel;
    if (state == SND_SUBLEVEL_CASTLE_1F || state == SND_SUBLEVEL_CASTLE_2F || state == SND_SUBLEVEL_CASTLE_B1
        || state == SND_SUBLEVEL_PLAYROOM) {
        if (s_saved_music_volume < 0) {
            s_saved_music_volume = s_music_volume_target;
            s_saved_sub_volume = s_sub_volume_target;
            s_music_volume_target = SOUND_VOLUME_HALF;
            s_sub_volume_target = SOUND_VOLUME_HALF;
            s_volume_ramp_step = SOUND_VOLUME_RAMP_DUCK;
        }
    } else {
        NNS_SndPlayerPauseByPlayerNo(NCS_PLAYER_BGM_MAIN, 1);
        NNS_SndPlayerPauseByPlayerNo(NCS_PLAYER_BGM_SUB, 1);
    }
    stop_players_for_pause();
    NNS_SndPlayerStopSeqByPlayerNo(NCS_PLAYER_SE_SYSTEM, 1);
}

void unpause_music(void)
{
    signed char s = g_current_sublevel;
    if (s == SND_SUBLEVEL_CASTLE_1F || s == SND_SUBLEVEL_CASTLE_2F || s == SND_SUBLEVEL_CASTLE_B1
        || s == SND_SUBLEVEL_PLAYROOM) {
        signed char saved = s_saved_music_volume;
        if (saved < 0)
            return;
        s_music_volume_target = saved;
        signed char saved2 = s_saved_sub_volume;
        s_sub_volume_target = saved2;
        s_saved_music_volume = -1;
        return;
    }
    NNS_SndPlayerPauseByPlayerNo(NCS_PLAYER_BGM_MAIN, 0);
    NNS_SndPlayerPauseByPlayerNo(NCS_PLAYER_BGM_SUB, 0);
}
}

extern "C" void duck_music_volume(void)
{
    if (s_saved_music_volume >= 0)
        return;
    s_saved_music_volume = s_music_volume_target;
    s_saved_sub_volume = s_sub_volume_target;
    s_music_volume_target = SOUND_VOLUME_HALF;
    s_sub_volume_target = SOUND_VOLUME_HALF;
    s_volume_ramp_step = SOUND_VOLUME_RAMP_DUCK;
}

void restore_music_volume(void)
{
    signed char v = s_saved_music_volume;
    if (v < 0)
        return;
    s_music_volume_target = v;
    s_sub_volume_target = s_saved_sub_volume;
    s_saved_music_volume = -1;
}

void stop_minigame_music_and_sounds(void* c)
{
    NNS_SndPlayerStopSeqByPlayerNo(NCS_PLAYER_BGM_MAIN, (int)c);
    NNS_SndPlayerStopSeqByPlayerNo(NCS_PLAYER_BGM_SUB, (int)c);
    NNS_SndPlayerStopSeqByPlayerNo(NCS_PLAYER_SE_MINIGAME, (int)c);
    NNS_SndPlayerStopSeqByPlayerNo(NCS_PLAYER_SE_MG_PRIORITY, (int)c);
    NNS_SndPlayerStopSeqByPlayerNo(SOUND_PLAYER_LAST, (int)c);
}

void stop_minigame_sounds(int a)
{
    NNS_SndPlayerStopSeqByPlayerNo(NCS_PLAYER_SE_MINIGAME, a);
}

void update_music_volume(void)
{
    approach_linear(g_music_volume, s_music_volume_target << 12, s_volume_ramp_step);
    move_volume_unless_muted(&s_music_handle, g_music_volume >> 12, 0);
}

namespace Audio {
int change_music_volume(unsigned int a, int b)
{
    s_music_volume_target = a;
    s_volume_ramp_step = b;
    return g_music_volume == (s_music_volume_target << 12);
}
}

namespace Audio {
bool play_sub(unsigned int a, unsigned int b, unsigned int c, int d, int e)
{
    int x;
    if (c == 0) {
        if (!e) {
            x = g_sub_sound_id;
            if ((x >= 0 && x != a)
                || (g_sub_volume == 0 && s_music_volume_target == b && g_music_volume == (b << 12)))
                return true;
        }
    } else {
        x = g_sub_sound_id;
        if (x < 0 || e) {
            if (x != a) {
                g_sub_sound_id = a;
                if (a != NCS_BGM_MERRY && a != NCS_BGM_PUKKUN) {
                    if (a != NCS_BGM_MUGEN)
                        g_sub_volume = c & SOUND_SUB_VOLUME_MASK;
                }
                sound_start_seq(&s_sub_handle, a);
            }
        } else if (x != a) {
            return false;
        }
    }
    s_music_volume_target = (signed char)b;
    s_sub_volume_target = (signed char)c;
    s_volume_ramp_step = d;
    return g_music_volume == (b << 12) && g_sub_volume == (c << 12);
}
}

namespace Audio {
void load_and_set_music_layer3(unsigned int music_id)
{
    s_layer3_music = music_id;
    sound_start_seq(&s_music_handle, music_id);
}

void stop_loaded_music_layer3(void)
{
    int music_id = g_current_music_id;
    if (music_id < 0) {
        if (s_layer3_music < 0)
            return;
    }
    s_layer3_music = -1;
    int layer1_music = s_layer1_music;
    if (music_id == layer1_music) {
        int layer2_music = s_layer2_music;
        if (layer2_music >= 0) {
            sound_start_seq(&s_music_handle, layer2_music);
            return;
        }
    }
    if (music_id < 0 || layer1_music < 0)
        NNS_SndPlayerStopSeq(&s_music_handle, 0);
    else
        sound_start_seq(&s_music_handle, music_id);
}

void set_music(unsigned int player_no, unsigned int music_id)
{
    if (player_no != g_local_player_id)
        return;
    if (g_current_music_id < 0) {
        if (s_layer1_music >= 0)
            return;
    }
    int layer3_music = s_layer3_music;
    g_current_music_id = music_id;
    if (layer3_music >= 0)
        return;
    sound_start_seq(&s_music_handle, music_id);
}

void end_music(unsigned int player_no)
{
    if (g_current_music_id < 0)
        return;
    if (player_no != g_local_player_id)
        return;
    int layer1_music = s_layer1_music;
    int layer3_music = s_layer3_music;
    g_current_music_id = layer1_music;
    if (layer3_music >= 0)
        return;
    int layer2_music = s_layer2_music;
    if (layer2_music >= 0) {
        sound_start_seq(&s_music_handle, layer2_music);
        return;
    }
    if (layer1_music >= 0) {
        sound_start_seq(&s_music_handle, layer1_music);
        return;
    }
    NNS_SndPlayerStopSeq(&s_music_handle, 0);
}

void load_and_set_music_layer2(unsigned int j)
{
    int a = g_current_music_id;
    int b = s_layer1_music;
    s_layer2_music = j;
    if (a != b)
        return;
    sound_start_seq(&s_music_handle, j);
}

void stop_loaded_music_layer2(void)
{
    int a = g_current_music_id;
    if (a < 0) {
        if (s_layer2_music < 0)
            return;
    }
    s_layer2_music = -1;
    if (a < 0) {
        NNS_SndPlayerStopSeq(&s_music_handle, 0);
        return;
    }
    sound_start_seq(&s_music_handle, a);
}
}

void set_track_params(NNSSndHandle* handle, int flags, int volume, int pitch, int pan)
{
    if (flags & TRACK_PARAM_VOLUME)
        NNS_SndPlayerSetTrackVolume(handle, SOUND_ALL_TRACKS, volume);
    if (flags & TRACK_PARAM_PITCH)
        NNS_SndPlayerSetTrackPitch(handle, SOUND_ALL_TRACKS, pitch);
    if (flags & TRACK_PARAM_PAN)
        NNS_SndPlayerSetTrackPan(handle, SOUND_ALL_TRACKS, pan - SOUND_PAN_CENTER);
}

namespace Audio {
unsigned int play2_d(unsigned int seq_arc_no, unsigned int index)
{
    return player_play_sound_effect(&s_sound_effect_handle, seq_arc_no, index);
}
}

void play_sound_with_track_params(int seq_arc_no, int index, int flags, int volume, int pitch, int pan)
{
    player_play_sound_effect(&s_sound_effect_handle, seq_arc_no, index);
    set_track_params(&s_sound_effect_handle, flags, volume, pitch, pan);
}

void play_sound_with_track_pan(int seq_arc_no, int index, int track_mask, int pan)
{
    player_play_sound_effect(&s_sound_effect_handle, seq_arc_no, index);
    NNS_SndPlayerSetTrackPan(&s_sound_effect_handle, track_mask, pan);
}

extern "C" unsigned int sound_play_bank2_2_d(unsigned int a)
{
    return Audio::play2_d(NCS_SEQARC_SYSTEM, a);
}

extern "C" unsigned int sound_play_bank3_2_d(unsigned int a)
{
    return Audio::play2_d(NCS_SEQARC_SCENE, a);
}

namespace Audio {
unsigned int play_bank3_2_d(unsigned int a)
{
    return play2_d(NCS_SEQARC_SCENE, a);
}

unsigned int play_bank2_2_d(unsigned int a)
{
    return play2_d(NCS_SEQARC_SYSTEM, a);
}
}

extern "C" void play_bank2_at_screen_x(int a, int b)
{
    play_sound_with_track_params(NCS_SEQARC_SYSTEM, a, TRACK_PARAM_PAN, 0, 0, screen_x_to_pan(b));
}

int screen_x_to_pan(int a)
{
    int r = a * SOUND_SCREEN_PAN_SPAN / FX32_CONST(256) + SOUND_SCREEN_PAN_MIN;
    if (r < SOUND_SCREEN_PAN_MIN)
        return SOUND_SCREEN_PAN_MIN;
    if (r > SOUND_SCREEN_PAN_MAX)
        return SOUND_SCREEN_PAN_MAX;
    return r;
}

void play_bank2_with_track_params(int index, int flags, int volume, int pitch, int pan)
{
    play_sound_with_track_params(NCS_SEQARC_SYSTEM, index, flags, volume, pitch, pan);
}

void play_bank3_sound_at_position(unsigned int id, const FxVec3* v)
{
    Audio::Play(NCS_SEQARC_SCENE, id, *v);
}

extern "C" void play_bank3_sound_at(unsigned int id, const FxVec3* v)
{
    Audio::Play(NCS_SEQARC_SCENE, id, *v);
}

namespace Audio {
void play_bank3(u32 id, const FxVec3& pos)
{
    Play(NCS_SEQARC_SCENE, id, pos);
}

void play_bank0(u32 id, const FxVec3& pos)
{
    Play(NCS_SEQARC_PLAYER, id, pos);
}

void Play(unsigned int seq_arc_no, unsigned int index, const FxVec3& pos)
{
    char* param = (char*)NNS_SndArcGetSeqArcParam(seq_arc_no, index);
    int player_no = (unsigned char)param[5];
    if (player_no == NCS_PLAYER_SE_SCENE_TRG || player_no == NCS_PLAYER_SE_PLAYER_TRG) {
        Sound3dSlot* slot = sound_pick_voice_slot(&pos, seq_arc_no, index);
        if (slot == 0)
            return;
        player_play_sound_effect(&slot->handle, seq_arc_no, index);
        sound_slot_set_volume_pan_from_pos(slot, &pos);
        return;
    }
    if (sound_is_in_range(&pos, seq_arc_no, index) == 0)
        return;
    player_play_sound_effect(&s_sound_effect_handle, seq_arc_no, index);
    sound_set_volume_pan_from_pos(&s_sound_effect_handle, &pos);
}
}

extern "C" void sound_play_at_with_pitch(int seq_arc_no, int index, const FxVec3* pos, int pitch)
{
    int pitched_index = sound_select_id_for_pitch(index, pitch);
    if (sound_is_in_range(pos, seq_arc_no, pitched_index) == 0)
        return;
    player_play_sound_effect(&s_sound_effect_handle, seq_arc_no, pitched_index);
    sound_set_volume_pan_pitch_from_pos(&s_sound_effect_handle, pos, pitch);
}

int sound_play_if_not_active(int reg_id, int seq_arc_no, int index, short fade_frames)
{
    SndRegEntry* entry = (SndRegEntry*)snd_reg_table_find(&g_sound_registry, reg_id);
    if (entry) {
        entry->in_use = 1;
        return entry->id;
    }
    return g_sound_registry.add_sound(seq_arc_no, index, fade_frames);
}

int sound_keep_looping_with_track_params(
        int reg_id, int seq_arc_no, int index, int flags, int volume, int pitch, int pan, short fade_frames
)
{
    int track_flags = (int)(((long long)flags));
    int id;
    SndRegEntry* entry;

    id = sound_play_if_not_active(reg_id, seq_arc_no, index, fade_frames);
    entry = (SndRegEntry*)snd_reg_table_find(&g_sound_registry, id);
    if (entry != 0)
        set_track_params(&entry->handle, track_flags, volume, pitch, pan);
    return id;
}

void sound_apply_position(NNSSndHandle* handle, int type, int code, const FxVec3* arg)
{
    if (type == NCS_SEQARC_SCENE && code >= NCS_SE_SCL_BIRD0 && code <= NCS_SE_SCL_BIRD3) {
        sound_set_volume_pan_long_range(handle, arg);
        return;
    }
    if (type == NCS_SEQARC_SCENE && code == NCS_SE_SCL_TELESA) {
        sound_set_volume_pan_short_range(handle, arg);
        return;
    }
    if (type == NCS_SEQARC_SCENE && code == NCS_SE_SCL_FALL) {
        sound_set_volume_pan_long_range(handle, arg);
        return;
    }
    sound_set_volume_pan_from_pos(handle, arg);
}

namespace Audio {
int play_long(u32 reg_id, u32 seq_arc_no, u32 index, const FxVec3& pos, s16 fade_frames)
{
    if (sound_is_in_range(&pos, seq_arc_no, index) == 0)
        return 0;

    SndRegEntry* slot = (SndRegEntry*)snd_reg_table_find(&g_sound_registry, reg_id);
    if (slot) {
        slot->in_use = 1;
        sound_apply_position(&slot->handle, seq_arc_no, index, &pos);
        return slot->id;
    }

    return g_sound_registry.add_sound_at(seq_arc_no, index, &pos, fade_frames);
}
}

extern "C" int play_bank2_if_not_active(int handle, int index, short fade_frames)
{
    return sound_play_if_not_active(handle, NCS_SEQARC_SYSTEM, index, fade_frames);
}

extern "C" int sound_keep_looping_at_scaled(
        int reg_id, int seq_arc_no, int index, const FxVec3* pos, int scale, short fade_frames
)
{
    SndRegEntry* entry;
    if (sound_is_in_range(pos, seq_arc_no, index) == 0)
        return 0;
    entry = (SndRegEntry*)snd_reg_table_find(&g_sound_registry, reg_id);
    if (entry != 0) {
        entry->in_use = 1;
        sound_set_volume_pan_from_pos_scaled(&entry->handle, pos, scale);
        return entry->id;
    }
    return g_sound_registry.add_sound_at_ex(seq_arc_no, index, pos, scale, fade_frames);
}

extern "C" int sound_keep_looping_at_with_pitch(
        int reg_id, int seq_arc_no, int index, int track_mask, int pitch, const FxVec3* pos, short fade_frames
)
{
    SndRegEntry* entry;
    if (sound_is_in_range(pos, seq_arc_no, index) == 0)
        return 0;
    entry = (SndRegEntry*)snd_reg_table_find(&g_sound_registry, reg_id);
    if (entry != 0) {
        NNSSndHandle* slot = &entry->handle;
        entry->in_use = 1;
        sound_set_volume_pan_from_pos(slot, pos);
        NNS_SndPlayerSetTrackPitch(slot, track_mask, pitch);
        return entry->id;
    } else {
        int id = g_sound_registry.add_sound_at(seq_arc_no, index, pos, fade_frames);
        SndRegEntry* new_entry = (SndRegEntry*)snd_reg_table_find(&g_sound_registry, id);
        if (new_entry != 0)
            NNS_SndPlayerSetTrackPitch(&new_entry->handle, track_mask, pitch);
        return id;
    }
}

unsigned int play_char_voice2_d(unsigned int character, unsigned int voice)
{
    return Audio::play2_d(NCS_SEQARC_VOICE, voice + s_voice_bank_offsets[character]);
}

namespace Audio {
unsigned int play_char_voice(unsigned int character, unsigned int voice, const FxVec3& pos)
{
    return ((unsigned int (*)(unsigned int, unsigned int, const FxVec3&)
    )Play)(1, voice + s_voice_bank_offsets[character], pos);
}
}

int play_char_voice_long(
        unsigned int reg_id, unsigned int character, unsigned int voice, const FxVec3* pos, short fade_frames
)
{
    voice += s_voice_bank_offsets[character];
    return Audio::play_long(reg_id, 1, voice, *pos, fade_frames);
}

namespace Audio {
void load_group_and_set_bank(int a, int b)
{
    if (link_is_not_host() != 0) {
        if (a != NCS_GRP_VS_ALL)
            return;
        link_check_file_result(load_sound_group((void*)a, s_snd_heap));
        s_current_bank = b;
        s_loaded_group = a;
        return;
    }
    if (a == 0) {
        load_sound_group((void*)a, s_snd_heap);
        s_heap_state_after_base_group = NNS_SndHeapSaveState(s_snd_heap);
    } else if (s_loaded_group != a) {
        NNS_SndHeapLoadState(s_snd_heap, s_heap_state_after_base_group);
        load_sound_group((void*)a, s_snd_heap);
        s_heap_state_before_voices = NNS_SndHeapSaveState(s_snd_heap);
    }
    s_current_bank = b;
    s_loaded_group = a;
    s_player_voice_group = 0;
}

void load_initial_group(int group)
{
    load_group_and_set_bank(group, 0x20);
}

void unset_player_voice_group(void)
{
    s_player_voice_group = 0;
}
}

void sound_load_voice_group(void* self)
{
    if (!link_is_not_host()) {
        NNS_SndHeapLoadState(s_snd_heap, s_heap_state_before_voices);
        load_sound_group(self, s_snd_heap);
        s_heap_state_after_voices = NNS_SndHeapSaveState(s_snd_heap);
    }
    s_player_voice_group = (unsigned char)(int)self;
}

namespace Audio {
void reset_player_voice_group(void)
{
    if (link_is_not_host() == 0) {
        NNS_SndHeapLoadState(s_snd_heap, s_heap_state_before_voices);
    }
    s_player_voice_group = 0;
}
}

int sound_load_group_above_voices(void* c)
{
    int x = link_is_not_host();
    if (x != 0)
        return x;
    NNS_SndHeapLoadState(s_snd_heap, s_heap_state_after_voices);
    return load_sound_group(c, s_snd_heap);
}

void* sound_alloc_free_heap(int* out)
{
    int r = NNS_SndHeapGetFreeSize(s_snd_heap);
    void* block = NNS_SndHeapAlloc(s_snd_heap, r, 0, 0, 0);
    if (out != 0)
        *out = r;
    return block;
}

int player_play_sound_effect(NNSSndHandle* handle, int seqArcNo, int index)
{
    if (g_sound_initialized == 0)
        return 1;
    if (seqArcNo != NCS_SEQARC_SCENE)
        return NNS_SndArcPlayerStartSeqArc(handle, seqArcNo, index);
    return NNS_SndArcPlayerStartSeqArcEx(handle, -1, s_current_bank, -1, seqArcNo, index);
}

int sound_start_seq(NNSSndHandle* handle, int seq_no)
{
    int started = NNS_SndArcPlayerStartSeq(handle, seq_no);
    if (started != 0 && handle == &s_music_handle) {
        music_track_fades_reset();
        compute_music_track_mode();
        if (s_music_track_mode >= 0) {
            music_track_fades_set_mode(handle, s_music_track_mode);
        }
    }
    return started;
}

extern "C" void sound_enter_sleep(void)
{
    begin_sleep();
}

extern "C" void sound_leave_sleep(void)
{
    sound_engine_end_sleep();
}

extern "C" void sound_set_output_effect(int self)
{
    if (g_sound_initialized == 0)
        return;
    switch (self) {
        case CAPTURE_EFFECT_SURROUND:
            set_player_limits_for_surround();
            break;
        case CAPTURE_EFFECT_ECHO:
            set_player_limits_for_echo();
            break;
        default:
            set_player_limits_for_no_effect();
            break;
    }
    capture_effect_set_kind(self);
}

extern "C" void sound_set_range1(void)
{
    set_sound_range1();
}

extern "C" void sound_set_range2(void)
{
    set_sound_range2();
}

void sound_set_range3(void)
{
    set_sound_range3();
}

extern "C" void sound_set_range4(void)
{
    set_sound_range4();
}

void sound_set_range5(void)
{
    Audio::set_sound_range5();
}

void sound_set_range6(void)
{
    set_sound_range6();
}

extern "C" void sound_set_range7(void)
{
    Audio::set_sound_range7();
}

extern "C" void sound_set_range0(void)
{
    Audio::set_sound_range0();
}

void disable_sound_players_for_credits(void)
{
    u32 i;
    s32 zero;
    zero = 0;
    for (i = 0; i < NUM_PLAYER_SEQ_LIMITS; i++)
        Audio::SeqPlayer::set_playable_seq_count(s_player_seq_limits[i].player_id, zero);
}

void restore_sound_player_limits(void)
{
    u32 i;
    for (i = 0; i < NUM_PLAYER_SEQ_LIMITS; i++)
        Audio::SeqPlayer::set_playable_seq_count(
                s_player_seq_limits[i].player_id, s_player_seq_limits[i].max_seq
        );
}

void stop_players_for_pause(void)
{
    unsigned int i;
    unsigned char* p = (unsigned char*)s_players_stopped_on_pause;
    for (i = 0; i < NUM_PLAYERS_STOPPED_ON_PAUSE; i++) {
        NNS_SndPlayerStopSeqByPlayerNo(*p, 1);
        p = p + 1;
    }
}

void pause_music_immediately(void)
{
    NNS_SndPlayerPauseByPlayerNo(NCS_PLAYER_BGM_MAIN, 1);
    NNS_SndPlayerPauseByPlayerNo(NCS_PLAYER_BGM_SUB, 1);
    stop_players_for_pause();
}

void reset_music_volumes(void)
{
    int v = g_sub_sound_id;
    g_music_volume = SOUND_VOLUME_MAX_Q12;
    s_music_volume_target = SOUND_VOLUME_MAX;
    s_volume_ramp_step = SOUND_VOLUME_MAX_Q12;
    if (v >= 0) {
        g_sub_sound_id = -1;
        NNS_SndPlayerStopSeq(&s_sub_handle, 0);
    }
    s_layer3_music = -1;
    s_layer2_music = -1;
    g_sub_volume = 0;
    s_sub_volume_target = 0;
    s_saved_music_volume = -1;
}

void SndRegEntry::start_sound(int reg_id, int seq_arc_no, int index, short fade_frames_value)
{
    id = reg_id;
    fade_frames = fade_frames_value;
    in_use = 1;
    prev = 0;
    next = 0;
    player_play_sound_effect(&handle, seq_arc_no, index);
}

void SndRegEntry::start_sound_at(
        int reg_id, int seq_arc_no, int index, const FxVec3* pos, short fade_frames_value
)
{
    start_sound(reg_id, seq_arc_no, index, fade_frames_value);
    sound_apply_position(&handle, seq_arc_no, index, pos);
}

void SndRegEntry::start_sound_at_ex(
        int reg_id, int seq_arc_no, int index, const FxVec3* pos, int scale, short fade_frames_value
)
{
    start_sound(reg_id, seq_arc_no, index, fade_frames_value);
    sound_set_volume_pan_from_pos_scaled(&handle, pos, scale);
}

int SndRegEntry::stop_sound()
{
    NNS_SndPlayerStopSeq(&handle, fade_frames);
    id = 0;
    return 0;
}

void snd_reg_table_clear(void* vc)
{
    SndRegTable* c = (SndRegTable*)vc;
    int i;
    SndRegEntry* p = c->entries;
    do {
        p->id = 0;
        p++;
    } while (p != c->entries + SND_REG_NUM_ENTRIES);
    c->counter = 0;
    c->cursor = 0;
    for (i = 0; i < SND_REG_NUM_BUCKETS; i++)
        c->buckets[i] = 0;
}

void SndRegTable::init_handles()
{
    SndRegEntry* p = entries;
    int i;
    for (i = 0; i < SND_REG_NUM_ENTRIES; i++) {
        NNS_SndHandleInit(&p->handle);
        p++;
    }
}

void snd_reg_table_sweep(void* vbase)
{
    SndRegTable* base = (SndRegTable*)vbase;
    SndRegEntry* e = base->entries;
    int i;
    for (i = 0; i < SND_REG_NUM_ENTRIES; i++) {
        if (e->id) {
            if (e->in_use == 1) {
                e->in_use = 0;
            } else {
                snd_reg_table_unlink((char*)base, (char*)e);
                base->cursor = (unsigned char)i;
            }
        }
        e++;
    }
}

void snd_reg_table_unlink_all(void* vbase)
{
    SndRegTable* base = (SndRegTable*)vbase;
    SndRegEntry* e = base->entries;
    int i;
    for (i = 0; i < SND_REG_NUM_ENTRIES; i++) {
        if (e->id) {
            e->in_use = 0;
            snd_reg_table_unlink((char*)base, (char*)e);
            base->cursor = (unsigned char)i;
        }
        e++;
    }
}

void* snd_reg_table_find(SndRegTable* table, int id)
{
    if (id == 0)
        return 0;
    SndRegTable* reg = table;
    int idx_value = id & SND_REG_BUCKET_MASK;
    SndRegEntry* node = reg->buckets[idx_value];
    while (node) {
        if (id == node->id)
            return node;
        node = node->next;
    }
    return 0;
}

int SndRegTable::add_sound(int seq_arc_no, int index, short fade_frames)
{
    int i = 0;
    do {
        if (entries[cursor].id == 0) {
            counter += 1;
            if (counter == 0) {
                counter += 1;
            }
            entries[cursor].start_sound(counter, seq_arc_no, index, fade_frames);
            snd_reg_table_link(this, &entries[cursor]);
            return counter;
        }
        cursor = (cursor + 1) % SND_REG_NUM_ENTRIES;
    } while (++i < SND_REG_NUM_ENTRIES);
    return 0;
}

int SndRegTable::add_sound_at(int seq_arc_no, int index, const FxVec3* pos, short fade_frames)
{
    int i;
    for (i = 0; i < SND_REG_NUM_ENTRIES; i++) {
        if (entries[cursor].id == 0) {
            counter += 1;
            if (counter == 0)
                counter += 1;
            entries[cursor].start_sound_at(counter, seq_arc_no, index, pos, fade_frames);
            snd_reg_table_link(this, &entries[cursor]);
            return counter;
        }
        cursor = (cursor + 1) % SND_REG_NUM_ENTRIES;
    }
    return 0;
}

int SndRegTable::add_sound_at_ex(int seq_arc_no, int index, const FxVec3* pos, int scale, short fade_frames)
{
    SndRegTable* reg = this;
    int i;
    for (i = 0; i < SND_REG_NUM_ENTRIES; i++) {
        if (reg->entries[reg->cursor].id == 0) {
            reg->counter = reg->counter + 1;
            if (reg->counter == 0)
                reg->counter = reg->counter + 1;
            reg->entries[reg->cursor].start_sound_at_ex(
                    reg->counter, seq_arc_no, index, pos, scale, fade_frames
            );
            snd_reg_table_link(this, &reg->entries[reg->cursor]);
            return reg->counter;
        }
        reg->cursor = (u8)((reg->cursor + 1) % SND_REG_NUM_ENTRIES);
    }
    return 0;
}

void snd_reg_table_link(SndRegTable* table, SndRegEntry* n)
{
    SndRegTable* reg = table;
    SndRegEntry* e = n;
    int idx_value = e->id & SND_REG_BUCKET_MASK;
    SndRegEntry* head = reg->buckets[idx_value];
    if (head == 0) {
        reg->buckets[idx_value] = e;
    } else {
        head->prev = e;
        e->next = reg->buckets[idx_value];
        reg->buckets[idx_value] = e;
    }
}

int snd_reg_table_unlink(char* table, char* n)
{
    SndRegTable* reg = (SndRegTable*)table;
    SndRegEntry* e = (SndRegEntry*)n;
    SndRegEntry* prev = e->prev;
    SndRegEntry* next = e->next;
    if (prev == 0) {
        int idx_value = e->id & SND_REG_BUCKET_MASK;
        reg->buckets[idx_value] = next;
    } else {
        prev->next = next;
    }
    if (next) {
        next->prev = prev;
    }
    return ((SndRegEntry*)n)->stop_sound();
}

u8 g_sound_and_save_bss[0x1348];
