#ifndef SOUND_H
#define SOUND_H

#ifdef __cplusplus

#include "base_types.h"

struct dActor_c;

extern "C" {
void PlayBank3SoundAt(unsigned int, const Vector3 *);
unsigned int Sound_PlayBank2_2D(unsigned int);
}

extern "C" {
void Sound_PlayAtWithPitch(int, int, const Vector3 *, int);
int Sound_KeepLoopingAtScaled(int, int, int, const Vector3 *, int, short);
int Sound_KeepLoopingAtWithPitch(int, int, int, int, int, const Vector3 *, short);
}

namespace Sound {
void PlayBank3(u32 id, const Vector3 &pos);

struct InfoSequenceEntry {
    u32 fileId;
    u16 bankId;
    u8 volume;
    u8 channelPriority;
    u8 playerPriority;
    u8 playerNumber;

    static InfoSequenceEntry *GetWithID(int id);
};

struct InfoInstrumentBankEntry {
    u32 fileId;
    u16 waveArchiveIds[4];

    static InfoInstrumentBankEntry *GetWithID(int id);
};

struct Player {
    static void SetPlayableSeqCount(int index, int count);
};

void Play(u32, u32, const Vector3 &v);
u32 Play2D(u32, u32);
void PlayBank0(u32 id, const Vector3 &pos);
u32  PlayBank2_2D(u32);
u32 PlayBank3_2D(u32);
u32  PlayCharVoice(u32, u32, const Vector3 &v);
int  PlayLong(u32 handle, u32, u32, const Vector3 &pos, s16);
bool PlaySub(u32, u32, u32, fx32, int);

#define SOUND_VOLUME_MAX    0x7f
#define SOUND_VOLUME_DUCKED 0x14
#define SOUND_VOLUME_HALF   0x40
#define SOUND_PAN_MAX       63
#define SOUND_PAN_MIN       (-64)
#define NUM_SOUND_MODES     3
#define MUSIC_FADE_FRAMES   60
int ChangeMusicVolume(u32, fx32);
int  PlaySecretSound(dActor_c *actor, u16 *counter);

void PauseMusic();
void UnpauseMusic();
void LoadInitialGroup(int group);
void LoadGroupAndSetBank(int, int);
void LoadAndSetMusic_Layer1(int);
void StopLoadedMusic_Layer1(u32);
void LoadAndSetMusic_Layer2(u32);
void StopLoadedMusic_Layer2();
void LoadAndSetMusic_Layer3(u32);
void StopLoadedMusic_Layer3();

void SetSoundRange0();
void SetSoundRange7();
void SetSoundRange5();

void SetMusic(u32, u32);
void EndMusic(u32);

void UnsetPlayerVoiceGroup();
}

#endif

#endif
