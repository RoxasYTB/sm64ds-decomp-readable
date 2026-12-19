#include "base_types.h"
#include "audio/sound_player.h"
#include "engine/watchdog/hang_detector.h"
#include "engine/heap/memory_api.h"
#include "engine/math/approach_helpers.h"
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
typedef void (*SndHeapDisposeCallback)(void *mem, u32 size, u32 data1, u32 data2);

extern "C" int NNS_SndArcPlayerStartSeqArc(void *a, u32 b, int c);
extern "C" int NNS_SndArcPlayerStartSeqArcEx(NNSSndHandle *handle, int b, int c, int d, int e, int f);
extern "C" u32 NNS_SndHeapGetFreeSize(struct SndHeap *heap);
extern "C" void NNS_SndHeapLoadState(struct SndHeap *heap, int level);
extern "C" void *NNS_SndHeapAlloc(struct SndHeap *heap, u32 size, SndHeapDisposeCallback callback,
                                  u32 data1, u32 data2);
extern "C" int Link_IsNotHost(void);
extern "C" s32 NNS_SndHeapSaveState(struct SndHeap *heap);
extern "C" int Link_CheckFileResult(int a);
extern "C" void NNS_SndPlayerStopSeqByPlayerNo(int a, int b);
extern "C" void NNS_SndPlayerPauseByPlayerNo(int a, int b);
extern "C" void NNS_SndPlayerStopSeq(NNSSndHandle *handle, int z);
struct NNSSndArc;
extern "C" void NNS_SndHandleInit(NNSSndHandle *p);
extern "C" void NNS_SndInit(void);
extern "C" struct SndHeap *NNS_SndHeapCreate(u32 addr, u32 size);
extern "C" void NNS_SndArcInit(NNSSndArc *arc, const char *path, struct SndHeap *heap,
                               int loadSymbols);
extern "C" int NNS_SndArcPlayerSetup(struct SndHeap *heap);
extern "C" void CaptureThread_Start(int arg);
extern "C" {
extern void CaptureEffect_Start(void *a, int b, int mode);
}

extern "C" int NNS_SndArcLoadGroup(unsigned int id, struct SndHeap *heap);
extern "C" int NNS_SndArcPlayerStartSeq(void *g, unsigned int x);
extern "C" {
extern void MusicTrackFades_Reset(void);
extern void MusicTrackFades_SetMode(NNSSndHandle *handle, int v);
extern void MusicTrackFades_FadeToMode(void *p, int s);
}

extern void MusicTrackFades_Update(NNSSndHandle *p);
extern "C" void NNS_SndMain(void);
extern "C" void *NNS_SndArcGetSeqArcParam(int a, int idx);
extern void CaptureEffect_SetKind(int self);
extern "C" void SoundEngine_EndSleep(void);
extern "C" void BeginSleep(void);

extern void MoveVolumeUnlessMuted(NNSSndHandle *handle, int vol, int mode);
extern int LoadSoundGroup(void *a, struct SndHeap *heap);
extern void Sound_InitArchive(void);
extern int ComputeMusicTrackMode(void);
extern void UpdateMusicVolume(void);
extern void SetTrackParams(NNSSndHandle *handle, int flags, int c, int d, int e);
extern void PlaySoundWithTrackParams(int a0, int a1, int a2, int a3, int a4, int a5);
extern int ScreenXToPan(int a);
extern void Sound_ApplyPosition(NNSSndHandle *handle, int type, int code, const Vector3 *arg);
extern int Sound_StartSeq(NNSSndHandle *handle, int x);
extern void StopPlayersForPause(void);
extern void ResetMusicVolumes(void);
struct SndRegTable;
struct SndRegEntry;
extern void SndRegTable_Sweep(void *base);
extern void *SndRegTable_Find(SndRegTable *table, int id);
extern void SndRegTable_Link(SndRegTable *table, SndRegEntry *n);
extern int SndRegTable_Unlink(char *table, char *n);
extern int Player_PlaySoundEffect(NNSSndHandle *handle, int seqArcNo, int index);
extern int Sound_PlayIfNotActive(int a, int b, int c, short d);

static signed char sSavedMusicVolume = -1;
static signed char sSavedSubVolume = -1;

static signed char sCurrentBank = -1;

static signed char sMusicVolumeTarget = 0x7f;

int gSubSoundID = -1;

int gMusicTrackModeOverride = -1;

static int sMusicTrackMode = -1;

static int sLayer1Music = -1;
static int sLayer2Music = -1;
static int sLayer3Music = -1;

static signed char sSubVolumeTarget;

unsigned char gSoundMuted;

static unsigned char sPlayerVoiceGroup;

static unsigned char sLoadedGroup;

unsigned char gSoundInitialized;

static int sHeapStateBeforeVoices;
static int sHeapStateAfterVoices;
static int sTeresaHouseAmbience;
int gMusicVolume;
static int sVolumeRampStep;

static struct SndHeap *sSndHeap;

int gSubVolume;

static NNSSndHandle sMusicHandle;
static NNSSndHandle sSoundEffectHandle;

static int sHeapStateAfterBaseGroup;

int gCurrentMusicID;

static NNSSndHandle sSubHandle;

static char sSndArc[0x88];

extern int gCaptureEffectBuffer;
extern unsigned char gLocalPlayerId;
extern signed char gCurrentSublevel;
extern daPly_c *gPlayers[];
extern signed char gCurrentAreaId;
extern const unsigned char sVoiceBankOffsets[8] = {
    0, 64, 128, 192, 192, 0, 0, 0,
};

extern const u8 sPlayersStoppedOnPause[12] = {
    2, 3, 4, 5, 6, 7, 8, 9, 10, 17, 15, 0,
};

typedef struct {
    int playerID;
    int maxSeq;
} SoundPlayerDefault;

static SoundPlayerDefault sPlayerSeqLimits[NUM_PLAYER_SEQ_LIMITS] = {
    {9, 6}, {10, 3}, {15, 1}, {17, 5}, {18, 1}, {19, 1}, {28, 1}, {13, 3}, {2, 2}, {3, 1},
};

typedef struct SndRegEntry {
    int id;
    short fadeFrames;
    unsigned char inUse;
    unsigned char pad7[1];
    NNSSndHandle handle;
    struct SndRegEntry *prev;
    struct SndRegEntry *next;

    void StartSound(int a1, int a2, int a3, short a5);
    void StartSoundAt(int a1, int a2, int a3, const Vector3 *s0, short s1);
    void StartSoundAtEx(int a1, int a2, int a3, const Vector3 *s0, int s1, short s2);
    int StopSound();
} SndRegEntry;

void SndRegTable_Clear(void *vc);

typedef struct SndRegTable {
    int counter;
    unsigned char cursor;
    unsigned char pad5[3];
    SndRegEntry entries[SND_REG_NUM_ENTRIES];
    SndRegEntry *buckets[SND_REG_NUM_BUCKETS];

    int AddSoundAt(int a1, int a2, const Vector3 *a3, short s1);
    int AddSound(int a1, int a2, short a3);
    void InitHandles();
    int AddSoundAtEx(int a1, int a2, const Vector3 *a3, int s0, short s1);

    SndRegTable() {
        SndRegTable_Clear(this);
    }
} SndRegTable;

SndRegTable gSoundRegistry;

void MoveVolumeUnlessMuted(NNSSndHandle *handle, int b, int c) {
    if (gSoundMuted != 0) {
        c = b = 0;
    }
    NNS_SndPlayerMoveVolume(handle, b, c);
}

int LoadSoundGroup(void *a, struct SndHeap *heap) {
    int s = Watchdog_Suspend(&gWatchdog);
    int r = NNS_SndArcLoadGroup((u32)a, heap);
    Watchdog_ResetBase(&gWatchdog);
    Watchdog_SetSuspended(&gWatchdog, s);
    return r;
}

void InitSound(void) {
    ((void (*)(int))Sound_InitArchive)(0);
}

void Sound_InitArchive(void) {
    const char *path;
    NNS_SndInit();
    sSndHeap = NNS_SndHeapCreate((u32)Memory::Allocate(SOUND_HEAP_SIZE), SOUND_HEAP_SIZE);
    path = "/data/sound_data.sdat";
    Watchdog_ResetBase(&gWatchdog);
    NNS_SndArcInit((NNSSndArc *)&sSndArc, path, sSndHeap, 0);
    Watchdog_ResetBase(&gWatchdog);
    NNS_SndArcPlayerSetup(Link_IsNotHost() == 0 ? sSndHeap : 0);
    if (Link_IsNotHost() == 0) {
        Watchdog_ResetBase(&gWatchdog);
        LoadSoundGroup((void *)1, sSndHeap);
        Watchdog_ResetBase(&gWatchdog);
    }
    NNS_SndHandleInit(&sMusicHandle);
    NNS_SndHandleInit(&sSubHandle);
    NNS_SndHandleInit(&sSoundEffectHandle);
    gSoundRegistry.InitHandles();
    Sound2_Init(&sSndArc);
    CaptureThread_Start(2);
    CaptureEffect_Start(&gCaptureEffectBuffer, 0x1000, CAPTURE_EFFECT_NONE);
    gSoundInitialized = 1;
}

extern "C" void Sound_Update(void) {
    if (gSoundInitialized == 0)
        return;
    UpdateMusicVolume();
    if (gSubSoundID >= 0) {
        ApproachLinear(gSubVolume, sSubVolumeTarget << 0xc, sVolumeRampStep);
        MoveVolumeUnlessMuted(&sSubHandle, gSubVolume >> 0xc, 0);
        if (gSubVolume == 0) {
            gSubSoundID = -1;
            NNS_SndPlayerStopSeq(&sSubHandle, 0);
        }
    }
    int s = ComputeMusicTrackMode();
    if (s >= 0) {
        MusicTrackFades_FadeToMode(&sMusicHandle, s);
    }
    MusicTrackFades_Update(&sMusicHandle);
    NNS_SndMain();
    SndRegTable_Sweep(&gSoundRegistry);
}

namespace Sound {
void LoadAndSetMusic_Layer1(int j)
{
    sMusicTrackMode = -1;
    gMusicTrackModeOverride = -1;
    sTeresaHouseAmbience = 0;
    if (j < 0) {
        NNS_SndPlayerStopSeq(&sMusicHandle, 0);
    } else {
        if (!(gSubSoundID >= 0 && gCurrentMusicID >= 0 && sLayer1Music == j))
            Sound_StartSeq(&sMusicHandle, j);
        MoveVolumeUnlessMuted(&sMusicHandle, SOUND_VOLUME_MAX, 0);
        NNS_SndPlayerStopSeq(&sSubHandle, 0);
    }
    gCurrentMusicID = j;
    sLayer1Music = j;
    ResetMusicVolumes();
}
}

int ComputeMusicTrackMode(void) {
    daPly_c *player = gPlayers[gLocalPlayerId];
    int state;
    int flag;
    int result;

    if (player == 0)
        return -1;
    flag = (player->mIsUnderwater != 0);
    state = gCurrentSublevel;
    result = -1;
    if (state == SND_SUBLEVEL_KAIZOKU_IRIE) {
        result = gMusicTrackModeOverride;
        if (result < 0) {
            if (flag)
                result = MUSIC_TRACK_MODE_WATER_BASE;
            else
                result = MUSIC_TRACK_MODE_WATER_SILENT;
        }
    } else if (state == SND_SUBLEVEL_KAIZOKU_SHIP) {
        result = flag ? MUSIC_TRACK_MODE_WATER_SILENT : MUSIC_TRACK_MODE_WATER_FULL;
    } else if (state == SND_SUBLEVEL_WATER_LAND) {
        if (gCurrentAreaId == 0)
            result = MUSIC_TRACK_MODE_WATER_SILENT;
        else
            result = flag ? MUSIC_TRACK_MODE_WATER_BASE : MUSIC_TRACK_MODE_WATER_FULL;
    } else if (state == SND_SUBLEVEL_TERESA_HOUSE) {
        if (gCurrentAreaId == 0)
            sTeresaHouseAmbience = Sound_PlayIfNotActive(sTeresaHouseAmbience, NCS_SEQARC_SCENE, NCS_SE_SCL_TELESA, 0);
        result = (gCurrentAreaId == 0) ? MUSIC_TRACK_MODE_OBAKE_OFF : MUSIC_TRACK_MODE_OBAKE_ON;
    } else if (state == SND_SUBLEVEL_CAVE) {
        result = (player->mPos.y < -FX32_CONST(450)) ? MUSIC_TRACK_MODE_DUNGEON_ALT : MUSIC_TRACK_MODE_DUNGEON_MAIN;
    } else if (state == SND_SUBLEVEL_WATER_CITY) {
        result = (player->mPos.y < 0) ? MUSIC_TRACK_MODE_DUNGEON_ALT : MUSIC_TRACK_MODE_DUNGEON_MAIN;
    }
    if (result >= 0 && result != sMusicTrackMode) {
        sMusicTrackMode = result;
        return result;
    }
    return -1;
}

namespace Sound {
void StopLoadedMusic_Layer1(unsigned int arg)
{
    gCurrentMusicID = ~0u;
    NNS_SndPlayerStopSeq(&sMusicHandle, arg);
}

void PauseMusic(void)
{
    int state = gCurrentSublevel;
    if (state == SND_SUBLEVEL_CASTLE_1F || state == SND_SUBLEVEL_CASTLE_2F || state == SND_SUBLEVEL_CASTLE_B1 || state == SND_SUBLEVEL_PLAYROOM) {
        if (sSavedMusicVolume < 0) {
            sSavedMusicVolume = sMusicVolumeTarget;
            sSavedSubVolume = sSubVolumeTarget;
            sMusicVolumeTarget = SOUND_VOLUME_HALF;
            sSubVolumeTarget = SOUND_VOLUME_HALF;
            sVolumeRampStep = SOUND_VOLUME_RAMP_DUCK;
        }
    } else {
        NNS_SndPlayerPauseByPlayerNo(NCS_PLAYER_BGM_MAIN, 1);
        NNS_SndPlayerPauseByPlayerNo(NCS_PLAYER_BGM_SUB, 1);
    }
    StopPlayersForPause();
    NNS_SndPlayerStopSeqByPlayerNo(NCS_PLAYER_SE_SYSTEM, 1);
}

void UnpauseMusic(void)
{
    signed char s = gCurrentSublevel;
    if (s == SND_SUBLEVEL_CASTLE_1F || s == SND_SUBLEVEL_CASTLE_2F || s == SND_SUBLEVEL_CASTLE_B1 || s == SND_SUBLEVEL_PLAYROOM) {
        signed char saved = sSavedMusicVolume;
        if (saved < 0) return;
        sMusicVolumeTarget = saved;
        signed char saved2 = sSavedSubVolume;
        sSubVolumeTarget = saved2;
        sSavedMusicVolume = -1;
        return;
    }
    NNS_SndPlayerPauseByPlayerNo(NCS_PLAYER_BGM_MAIN, 0);
    NNS_SndPlayerPauseByPlayerNo(NCS_PLAYER_BGM_SUB, 0);
}
}

extern "C" void DuckMusicVolume(void) {
    if (sSavedMusicVolume >= 0)
        return;
    sSavedMusicVolume = sMusicVolumeTarget;
    sSavedSubVolume = sSubVolumeTarget;
    sMusicVolumeTarget = SOUND_VOLUME_HALF;
    sSubVolumeTarget = SOUND_VOLUME_HALF;
    sVolumeRampStep = SOUND_VOLUME_RAMP_DUCK;
}

void RestoreMusicVolume(void) {
    signed char v = sSavedMusicVolume;
    if (v < 0) return;
    sMusicVolumeTarget = v;
    sSubVolumeTarget = sSavedSubVolume;
    sSavedMusicVolume = -1;
}

void StopMinigameMusicAndSounds(void *c) {
    NNS_SndPlayerStopSeqByPlayerNo(NCS_PLAYER_BGM_MAIN, (int)c);
    NNS_SndPlayerStopSeqByPlayerNo(NCS_PLAYER_BGM_SUB, (int)c);
    NNS_SndPlayerStopSeqByPlayerNo(NCS_PLAYER_SE_MINIGAME, (int)c);
    NNS_SndPlayerStopSeqByPlayerNo(NCS_PLAYER_SE_MG_PRIORITY, (int)c);
    NNS_SndPlayerStopSeqByPlayerNo(SOUND_PLAYER_LAST, (int)c);
}

void StopMinigameSounds(int a) {
    NNS_SndPlayerStopSeqByPlayerNo(NCS_PLAYER_SE_MINIGAME, a);
}

void UpdateMusicVolume(void) {
    ApproachLinear(gMusicVolume, sMusicVolumeTarget << 12, sVolumeRampStep);
    MoveVolumeUnlessMuted(&sMusicHandle, gMusicVolume >> 12, 0);
}

namespace Sound {
int ChangeMusicVolume(unsigned int a, int b) {
    sMusicVolumeTarget = a;
    sVolumeRampStep = b;
    return gMusicVolume == (sMusicVolumeTarget << 12);
}
}

namespace Sound {
bool PlaySub(unsigned int a, unsigned int b, unsigned int c, int d, int e) {
    int x;
    if (c == 0) {
        if (!e) {
            x = gSubSoundID;
            if ((x >= 0 && x != a) ||
                (gSubVolume == 0 && sMusicVolumeTarget == b && gMusicVolume == (b << 12)))
                return true;
        }
    } else {
        x = gSubSoundID;
        if (x < 0 || e) {
            if (x != a) {
                gSubSoundID = a;
                if (a != NCS_BGM_MERRY && a != NCS_BGM_PUKKUN) {
                    if (a != NCS_BGM_MUGEN)
                        gSubVolume = c & SOUND_SUB_VOLUME_MASK;
                }
                Sound_StartSeq(&sSubHandle, a);
            }
        } else if (x != a) {
            return false;
        }
    }
    sMusicVolumeTarget = (signed char)b;
    sSubVolumeTarget = (signed char)c;
    sVolumeRampStep = d;
    return gMusicVolume == (b << 12) && gSubVolume == (c << 12);
}
}

namespace Sound {
void LoadAndSetMusic_Layer3(unsigned int musicId)
{
    sLayer3Music = musicId;
    Sound_StartSeq(&sMusicHandle, musicId);
}

void StopLoadedMusic_Layer3(void)
{
    int a = gCurrentMusicID;
    if (a < 0) {
        if (sLayer3Music < 0)
            return;
    }
    sLayer3Music = -1;
    int b = sLayer1Music;
    if (a == b) {
        int e440 = sLayer2Music;
        if (e440 >= 0) {
            Sound_StartSeq(&sMusicHandle, e440);
            return;
        }
    }
    if (a < 0 || b < 0)
        NNS_SndPlayerStopSeq(&sMusicHandle, 0);
    else
        Sound_StartSeq(&sMusicHandle, a);
}

void SetMusic(unsigned int j1, unsigned int j2)
{
    if (j1 != gLocalPlayerId)
        return;
    if (gCurrentMusicID < 0) {
        if (sLayer1Music >= 0)
            return;
    }
    int e = sLayer3Music;
    gCurrentMusicID = j2;
    if (e >= 0) return;
    Sound_StartSeq(&sMusicHandle, j2);
}

void EndMusic(unsigned int playerNo) {
    if (gCurrentMusicID < 0)
        return;
    if (playerNo != gLocalPlayerId)
        return;
    int e43c = sLayer1Music;
    int e444 = sLayer3Music;
    gCurrentMusicID = e43c;
    if (e444 >= 0) return;
    int e440 = sLayer2Music;
    if (e440 >= 0) {
        Sound_StartSeq(&sMusicHandle, e440);
        return;
    }
    if (e43c >= 0) {
        Sound_StartSeq(&sMusicHandle, e43c);
        return;
    }
    NNS_SndPlayerStopSeq(&sMusicHandle, 0);
}

void LoadAndSetMusic_Layer2(unsigned int j)
{
    int a = gCurrentMusicID;
    int b = sLayer1Music;
    sLayer2Music = j;
    if (a != b) return;
    Sound_StartSeq(&sMusicHandle, j);
}

void StopLoadedMusic_Layer2(void)
{
    int a = gCurrentMusicID;
    if (a < 0) {
        if (sLayer2Music < 0)
            return;
    }
    sLayer2Music = -1;
    if (a < 0) {
        NNS_SndPlayerStopSeq(&sMusicHandle, 0);
        return;
    }
    Sound_StartSeq(&sMusicHandle, a);
}
}

void SetTrackParams(NNSSndHandle *handle, int flags, int c, int d, int e) {
    if (flags & TRACK_PARAM_VOLUME)
        NNS_SndPlayerSetTrackVolume(handle, SOUND_ALL_TRACKS, c);
    if (flags & TRACK_PARAM_PITCH)
        NNS_SndPlayerSetTrackPitch(handle, SOUND_ALL_TRACKS, d);
    if (flags & TRACK_PARAM_PAN)
        NNS_SndPlayerSetTrackPan(handle, SOUND_ALL_TRACKS, e - SOUND_PAN_CENTER);
}

namespace Sound {
unsigned int Play2D(unsigned int j1, unsigned int j2) {
    return Player_PlaySoundEffect(&sSoundEffectHandle, j1, j2);
}
}

void PlaySoundWithTrackParams(int a0, int a1, int a2, int a3, int a4, int a5) {
    Player_PlaySoundEffect(&sSoundEffectHandle, a0, a1);
    SetTrackParams(&sSoundEffectHandle, a2, a3, a4, a5);
}

void PlaySoundWithTrackPan(int r0, int r1, int r2, int r3) {
    Player_PlaySoundEffect(&sSoundEffectHandle, r0, r1);
    NNS_SndPlayerSetTrackPan(&sSoundEffectHandle, r2, r3);
}

extern "C" unsigned int Sound_PlayBank2_2D(unsigned int a) {
    return Sound::Play2D(NCS_SEQARC_SYSTEM, a);
}

extern "C" unsigned int Sound_PlayBank3_2D(unsigned int a) {
    return Sound::Play2D(NCS_SEQARC_SCENE, a);
}

namespace Sound {
unsigned int PlayBank3_2D(unsigned int a)
{
    return Play2D(NCS_SEQARC_SCENE, a);
}

unsigned int PlayBank2_2D(unsigned int a)
{
    return Play2D(NCS_SEQARC_SYSTEM, a);
}
}

extern "C" void PlayBank2AtScreenX(int a, int b) {
    PlaySoundWithTrackParams(NCS_SEQARC_SYSTEM, a, TRACK_PARAM_PAN, 0, 0, ScreenXToPan(b));
}

int ScreenXToPan(int a) {
    int r = a * SOUND_SCREEN_PAN_SPAN / FX32_CONST(256) + SOUND_SCREEN_PAN_MIN;
    if (r < SOUND_SCREEN_PAN_MIN) return SOUND_SCREEN_PAN_MIN;
    if (r > SOUND_SCREEN_PAN_MAX) return SOUND_SCREEN_PAN_MAX;
    return r;
}

void PlayBank2WithTrackParams(int a0, int a1, int a2, int a3, int s0) {
    PlaySoundWithTrackParams(NCS_SEQARC_SYSTEM, a0, a1, a2, a3, s0);
}

void PlayBank3SoundAtPosition(unsigned int id, const Vector3 *v) {
    Sound::Play(NCS_SEQARC_SCENE, id, *v);
}

extern "C" void PlayBank3SoundAt(unsigned int id, const Vector3 *v) {
    Sound::Play(NCS_SEQARC_SCENE, id, *v);
}

namespace Sound {
void PlayBank3(u32 id, const Vector3 &pos)
{
    Play(NCS_SEQARC_SCENE, id, pos);
}

void PlayBank0(u32 id, const Vector3 &pos)
{
    Play(NCS_SEQARC_PLAYER, id, pos);
}

void Play(unsigned int j1, unsigned int j2, const Vector3 &v)
{
    char *s = (char *)NNS_SndArcGetSeqArcParam(j1, j2);
    int t = (unsigned char)s[5];
    if (t == NCS_PLAYER_SE_SCENE_TRG || t == NCS_PLAYER_SE_PLAYER_TRG) {
        SoundSlot *slot = Sound_PickVoiceSlot(&v, j1, j2);
        if (slot == 0)
            return;
        Player_PlaySoundEffect(&slot->handle, j1, j2);
        SoundSlot_SetVolumePanFromPos(slot, &v);
        return;
    }
    if (Sound_IsInRange(&v, j1, j2) == 0)
        return;
    Player_PlaySoundEffect(&sSoundEffectHandle, j1, j2);
    Sound_SetVolumePanFromPos(&sSoundEffectHandle, &v);
}
}

extern "C" void Sound_PlayAtWithPitch(int a, int b, const Vector3 *c, int d) {
    int r4 = Sound_SelectIdForPitch(b, d);
    if (Sound_IsInRange(c, a, r4) == 0)
        return;
    Player_PlaySoundEffect(&sSoundEffectHandle, a, r4);
    Sound_SetVolumePanPitchFromPos(&sSoundEffectHandle, c, d);
}

int Sound_PlayIfNotActive(int a, int b, int c, short d) {
    SndRegEntry *o = (SndRegEntry *)SndRegTable_Find(&gSoundRegistry, a);
    if (o) {
        o->inUse = 1;
        return o->id;
    }
    return gSoundRegistry.AddSound(b, c, d);
}

int Sound_KeepLoopingWithTrackParams(int a, int b, int c, int d, int e, int f, int g, short h) {
    int dd = (int)(((long long)d));
    int x;
    SndRegEntry *p;

    x = Sound_PlayIfNotActive(a, b, c, h);
    p = (SndRegEntry *)SndRegTable_Find(&gSoundRegistry, x);
    if (p != 0)
        SetTrackParams(&p->handle, dd, e, f, g);
    return x;
}

void Sound_ApplyPosition(NNSSndHandle *handle, int type, int code, const Vector3 *arg) {
    if (type == NCS_SEQARC_SCENE && code >= NCS_SE_SCL_BIRD0 && code <= NCS_SE_SCL_BIRD3) {
        Sound_SetVolumePanLongRange(handle, arg);
        return;
    }
    if (type == NCS_SEQARC_SCENE && code == NCS_SE_SCL_TELESA) {
        Sound_SetVolumePanShortRange(handle, arg);
        return;
    }
    if (type == NCS_SEQARC_SCENE && code == NCS_SE_SCL_FALL) {
        Sound_SetVolumePanLongRange(handle, arg);
        return;
    }
    Sound_SetVolumePanFromPos(handle, arg);
}

namespace Sound {
int PlayLong(u32 handle, u32 a, u32 b, const Vector3 &pos, s16 e)
{
    if (Sound_IsInRange(&pos, a, b) == 0)
        return 0;

    SndRegEntry *slot = (SndRegEntry *)SndRegTable_Find(&gSoundRegistry, handle);
    if (slot) {
        slot->inUse = 1;
        Sound_ApplyPosition(&slot->handle, a, b, &pos);
        return slot->id;
    }

    return gSoundRegistry.AddSoundAt(a, b, &pos, e);
}
}

extern "C" int PlayBank2IfNotActive(int handle, int sound, short arg) {
    return Sound_PlayIfNotActive(handle, NCS_SEQARC_SYSTEM, sound, arg);
}

extern "C" int Sound_KeepLoopingAtScaled(int a0, int a1, int a2, const Vector3 *a3, int a4, short a5) {
    SndRegEntry *p;
    if (Sound_IsInRange(a3, a1, a2) == 0)
        return 0;
    p = (SndRegEntry *)SndRegTable_Find(&gSoundRegistry, a0);
    if (p != 0) {
        p->inUse = 1;
        Sound_SetVolumePanFromPosScaled(&p->handle, a3, a4);
        return p->id;
    }
    return gSoundRegistry.AddSoundAtEx(a1, a2, a3, a4, a5);
}

extern "C" int Sound_KeepLoopingAtWithPitch(int handle, int a1, int a2, int a3, int s0, const Vector3 *s1,
                             short s2) {
    SndRegEntry *e;
    if (Sound_IsInRange(s1, a1, a2) == 0)
        return 0;
    e = (SndRegEntry *)SndRegTable_Find(&gSoundRegistry, handle);
    if (e != 0) {
        NNSSndHandle *slot = &e->handle;
        e->inUse = 1;
        Sound_SetVolumePanFromPos(slot, s1);
        NNS_SndPlayerSetTrackPitch(slot, a3, s0);
        return e->id;
    } else {
        int n = gSoundRegistry.AddSoundAt(a1, a2, s1, s2);
        SndRegEntry *e2 = (SndRegEntry *)SndRegTable_Find(&gSoundRegistry, n);
        if (e2 != 0)
            NNS_SndPlayerSetTrackPitch(&e2->handle, a3, s0);
        return n;
    }
}

unsigned int PlayCharVoice2D(unsigned int a, unsigned int b) {
    return Sound::Play2D(NCS_SEQARC_VOICE, b + sVoiceBankOffsets[a]);
}

namespace Sound {
unsigned int PlayCharVoice(unsigned int a, unsigned int b, const Vector3 &v)
{
    return ((unsigned int (*)(unsigned int, unsigned int, const Vector3 &))Play)(
        1, b + sVoiceBankOffsets[a], v);
}
}

int PlayCharVoiceLong(unsigned int p0, unsigned int p1, unsigned int p2, const Vector3 *p3, short p4) {
    p2 += sVoiceBankOffsets[p1];
    return Sound::PlayLong(p0, 1, p2, *p3, p4);
}

namespace Sound {
void LoadGroupAndSetBank(int a, int b)
{
    if (Link_IsNotHost() != 0) {
        if (a != NCS_GRP_VS_ALL) return;
        Link_CheckFileResult(LoadSoundGroup((void *)a, sSndHeap));
        sCurrentBank = b;
        sLoadedGroup = a;
        return;
    }
    if (a == 0) {
        LoadSoundGroup((void *)a, sSndHeap);
        sHeapStateAfterBaseGroup = NNS_SndHeapSaveState(sSndHeap);
    } else if (sLoadedGroup != a) {
        NNS_SndHeapLoadState(sSndHeap, sHeapStateAfterBaseGroup);
        LoadSoundGroup((void *)a, sSndHeap);
        sHeapStateBeforeVoices = NNS_SndHeapSaveState(sSndHeap);
    }
    sCurrentBank = b;
    sLoadedGroup = a;
    sPlayerVoiceGroup = 0;
}

void LoadInitialGroup(int group)
{
    LoadGroupAndSetBank(group, 0x20);
}

void UnsetPlayerVoiceGroup(void)
{
    sPlayerVoiceGroup = 0;
}
}

void Sound_LoadVoiceGroup(void *self) {
    if (!Link_IsNotHost()) {
        NNS_SndHeapLoadState(sSndHeap, sHeapStateBeforeVoices);
        LoadSoundGroup(self, sSndHeap);
        sHeapStateAfterVoices = NNS_SndHeapSaveState(sSndHeap);
    }
    sPlayerVoiceGroup = (unsigned char)(int)self;
}

namespace Sound {
void ResetPlayerVoiceGroup(void)
{
    if (Link_IsNotHost() == 0) {
        NNS_SndHeapLoadState(sSndHeap, sHeapStateBeforeVoices);
    }
    sPlayerVoiceGroup = 0;
}
}

int Sound_LoadGroupAboveVoices(void *c) {
    int x = Link_IsNotHost();
    if (x != 0) return x;
    NNS_SndHeapLoadState(sSndHeap, sHeapStateAfterVoices);
    return LoadSoundGroup(c, sSndHeap);
}

void *Sound_AllocFreeHeap(int *out) {
    int r = NNS_SndHeapGetFreeSize(sSndHeap);
    void *block = NNS_SndHeapAlloc(sSndHeap, r, 0, 0, 0);
    if (out != 0)
        *out = r;
    return block;
}

int Player_PlaySoundEffect(NNSSndHandle *handle, int seqArcNo, int index) {
    if (gSoundInitialized == 0)
        return 1;
    if (seqArcNo != NCS_SEQARC_SCENE)
        return NNS_SndArcPlayerStartSeqArc(handle, seqArcNo, index);
    return NNS_SndArcPlayerStartSeqArcEx(handle, -1, sCurrentBank, -1, seqArcNo, index);
}

int Sound_StartSeq(NNSSndHandle *handle, int x) {
    int r4 = NNS_SndArcPlayerStartSeq(handle, x);
    if (r4 != 0 && handle == &sMusicHandle) {
        MusicTrackFades_Reset();
        ComputeMusicTrackMode();
        if (sMusicTrackMode >= 0) {
            MusicTrackFades_SetMode(handle, sMusicTrackMode);
        }
    }
    return r4;
}

extern "C" void Sound_EnterSleep(void) {
    BeginSleep();
}

extern "C" void Sound_LeaveSleep(void) {
    SoundEngine_EndSleep();
}

extern "C" void Sound_SetOutputEffect(int self) {
    if (gSoundInitialized == 0)
        return;
    switch (self) {
    case CAPTURE_EFFECT_SURROUND: SetPlayerLimitsForSurround(); break;
    case CAPTURE_EFFECT_ECHO: SetPlayerLimitsForEcho(); break;
    default: SetPlayerLimitsForNoEffect(); break;
    }
    CaptureEffect_SetKind(self);
}

extern "C" void Sound_SetRange1(void) {
    SetSoundRange1();
}

extern "C" void Sound_SetRange2(void) {
    SetSoundRange2();
}

void Sound_SetRange3(void) {
    SetSoundRange3();
}

extern "C" void Sound_SetRange4(void) {
    SetSoundRange4();
}

void Sound_SetRange5(void) {
    Sound::SetSoundRange5();
}

void Sound_SetRange6(void) {
    SetSoundRange6();
}

extern "C" void Sound_SetRange7(void) {
    Sound::SetSoundRange7();
}

extern "C" void Sound_SetRange0(void) {
    Sound::SetSoundRange0();
}

void DisableSoundPlayersForCredits(void) {
    u32 i;
    s32 zero;
    zero = 0;
    for (i = 0; i < NUM_PLAYER_SEQ_LIMITS; i++)
        Sound::Player::SetPlayableSeqCount(sPlayerSeqLimits[i].playerID, zero);
}

void RestoreSoundPlayerLimits(void) {
    u32 i;
    for (i = 0; i < NUM_PLAYER_SEQ_LIMITS; i++)
        Sound::Player::SetPlayableSeqCount(sPlayerSeqLimits[i].playerID,
                                           sPlayerSeqLimits[i].maxSeq);
}

void StopPlayersForPause(void) {
    unsigned int i;
    unsigned char *p = (unsigned char *)sPlayersStoppedOnPause;
    for (i = 0; i < NUM_PLAYERS_STOPPED_ON_PAUSE; i++) {
        NNS_SndPlayerStopSeqByPlayerNo(*p, 1);
        p = p + 1;
    }
}

void PauseMusicImmediately(void) {
    NNS_SndPlayerPauseByPlayerNo(NCS_PLAYER_BGM_MAIN, 1);
    NNS_SndPlayerPauseByPlayerNo(NCS_PLAYER_BGM_SUB, 1);
    StopPlayersForPause();
}

void ResetMusicVolumes(void) {
    int v = gSubSoundID;
    gMusicVolume = SOUND_VOLUME_MAX_Q12;
    sMusicVolumeTarget = SOUND_VOLUME_MAX;
    sVolumeRampStep = SOUND_VOLUME_MAX_Q12;
    if (v >= 0) {
        gSubSoundID = -1;
        NNS_SndPlayerStopSeq(&sSubHandle, 0);
    }
    sLayer3Music = -1;
    sLayer2Music = -1;
    gSubVolume = 0;
    sSubVolumeTarget = 0;
    sSavedMusicVolume = -1;
}

void SndRegEntry::StartSound(int a1, int a2, int a3, short a5) {
    id = a1;
    fadeFrames = a5;
    inUse = 1;
    prev = 0;
    next = 0;
    Player_PlaySoundEffect(&handle, a2, a3);
}

void SndRegEntry::StartSoundAt(int a1, int a2, int a3, const Vector3 *s0, short s1) {
    StartSound(a1, a2, a3, s1);
    Sound_ApplyPosition(&handle, a2, a3, s0);
}

void SndRegEntry::StartSoundAtEx(int a1, int a2, int a3, const Vector3 *s0, int s1, short s2) {
    StartSound(a1, a2, a3, s2);
    Sound_SetVolumePanFromPosScaled(&handle, s0, s1);
}

int SndRegEntry::StopSound() {
    NNS_SndPlayerStopSeq(&handle, fadeFrames);
    id = 0;
    return 0;
}

void SndRegTable_Clear(void *vc) {
    SndRegTable *c = (SndRegTable *)vc;
    int i;
    SndRegEntry *p = c->entries;
    do {
        p->id = 0;
        p++;
    } while (p != c->entries + SND_REG_NUM_ENTRIES);
    c->counter = 0;
    c->cursor = 0;
    for (i = 0; i < SND_REG_NUM_BUCKETS; i++) c->buckets[i] = 0;
}

void SndRegTable::InitHandles() {
    SndRegEntry *p = entries;
    int i;
    for (i = 0; i < SND_REG_NUM_ENTRIES; i++) {
        NNS_SndHandleInit(&p->handle);
        p++;
    }
}

void SndRegTable_Sweep(void *vbase) {
    SndRegTable *base = (SndRegTable *)vbase;
    SndRegEntry *e = base->entries;
    int i;
    for (i = 0; i < SND_REG_NUM_ENTRIES; i++) {
        if (e->id) {
            if (e->inUse == 1) {
                e->inUse = 0;
            } else {
                SndRegTable_Unlink((char *)base, (char *)e);
                base->cursor = (unsigned char)i;
            }
        }
        e++;
    }
}

void SndRegTable_UnlinkAll(void *vbase) {
    SndRegTable *base = (SndRegTable *)vbase;
    SndRegEntry *e = base->entries;
    int i;
    for (i = 0; i < SND_REG_NUM_ENTRIES; i++) {
        if (e->id) {
            e->inUse = 0;
            SndRegTable_Unlink((char *)base, (char *)e);
            base->cursor = (unsigned char)i;
        }
        e++;
    }
}

void *SndRegTable_Find(SndRegTable *table, int id) {
    if (id == 0) return 0;
    SndRegTable *reg = table;
    int idx = id & SND_REG_BUCKET_MASK;
    SndRegEntry *node = reg->buckets[idx];
    while (node) {
        if (id == node->id)
            return node;
        node = node->next;
    }
    return 0;
}

int SndRegTable::AddSound(int a1, int a2, short a3) {
    int i = 0;
    do {
        if (entries[cursor].id == 0) {
            counter += 1;
            if (counter == 0) {
                counter += 1;
            }
            entries[cursor].StartSound(counter, a1, a2, a3);
            SndRegTable_Link(this, &entries[cursor]);
            return counter;
        }
        cursor = (cursor + 1) % SND_REG_NUM_ENTRIES;
    } while (++i < SND_REG_NUM_ENTRIES);
    return 0;
}

int SndRegTable::AddSoundAt(int a1, int a2, const Vector3 *a3, short s1) {
    int i;
    for (i = 0; i < SND_REG_NUM_ENTRIES; i++) {
        if (entries[cursor].id == 0) {
            counter += 1;
            if (counter == 0)
                counter += 1;
            entries[cursor].StartSoundAt(counter, a1, a2, a3, s1);
            SndRegTable_Link(this, &entries[cursor]);
            return counter;
        }
        cursor = (cursor + 1) % SND_REG_NUM_ENTRIES;
    }
    return 0;
}

int SndRegTable::AddSoundAtEx(int a1, int a2, const Vector3 *a3, int s0, short s1) {
    SndRegTable *reg = this;
    int i;
    for (i = 0; i < SND_REG_NUM_ENTRIES; i++) {
        if (reg->entries[reg->cursor].id == 0) {
            reg->counter = reg->counter + 1;
            if (reg->counter == 0)
                reg->counter = reg->counter + 1;
            reg->entries[reg->cursor].StartSoundAtEx(reg->counter, a1, a2, a3, s0, s1);
            SndRegTable_Link(this, &reg->entries[reg->cursor]);
            return reg->counter;
        }
        reg->cursor = (u8)((reg->cursor + 1) % SND_REG_NUM_ENTRIES);
    }
    return 0;
}

void SndRegTable_Link(SndRegTable *table, SndRegEntry *n) {
    SndRegTable *reg = table;
    SndRegEntry *e = n;
    int idx = e->id & SND_REG_BUCKET_MASK;
    SndRegEntry *head = reg->buckets[idx];
    if (head == 0) {
        reg->buckets[idx] = e;
    } else {
        head->prev = e;
        e->next = reg->buckets[idx];
        reg->buckets[idx] = e;
    }
}

int SndRegTable_Unlink(char *table, char *n) {
    SndRegTable *reg = (SndRegTable *)table;
    SndRegEntry *e = (SndRegEntry *)n;
    SndRegEntry *prev = e->prev;
    SndRegEntry *next = e->next;
    if (prev == 0) {
        int idx = e->id & SND_REG_BUCKET_MASK;
        reg->buckets[idx] = next;
    } else {
        prev->next = next;
    }
    if (next) {
        next->prev = prev;
    }
    return ((SndRegEntry *)n)->StopSound();
}

u8 gSoundAndSaveBss[0x1348];
