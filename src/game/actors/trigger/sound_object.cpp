#include "game/actors/trigger/sound_object.h"
#include "audio/sound_player.h"
#include "audio/sound_ids.h"

#define ACTOR_SOUND_OBJ 359
#define SOUND_OBJ_LAST_ROW 7
#define SOUND_OBJ_ROW_KEEP_ON_LOUD_MUSIC 6
#define SOUND_OBJ_MAX_QUIET_FRAMES 10
#define SOUND_OBJ_FADE_OUT_FRAMES 15
#define SOUND_OBJ_LOOP_FADE_DIVISOR 5

#pragma opt_loop_invariants off

struct SoundObjRow {
    s32 soundID;
    s32 volume;
    u16 counterLimit;
    bool loop;
    u8 pad_0b;
};
typedef char SoundObjRow_size_must_be_0x0c[
    sizeof(SoundObjRow) == 0x0c ? 1 : -1];

struct SoundObjectCallbackOwner;

typedef int (SoundObjectCallbackOwner::*SoundObjectCallback)(u16 *);

extern "C" {
extern SoundObjRow gSoundObjRows[];
extern int gSubSoundID;
extern int gMusicVolume;
extern int gSubVolume;
}

extern int PlayStarSound(dActor_c *actor, u16 *counter);
int SoundObj_PlayRowSound(daSoundObj_c *self, u16 *counter);
int SoundObj_PlayRowSoundLooped(daSoundObj_c *self, u16 *counter);

namespace Sound {
int PlaySecretSound(dActor_c *actor, u16 *counter);
int PlaySmallSecretSound(dActor_c *actor, u16 *counter);
}

struct SoundObjStarter {
    int func;
    int thisAdjust;
};

SoundObjStarter sPlaySmallSecretSoundStarter = {(int)&Sound::PlaySmallSecretSound, 0};
SoundObjStarter sSoundObjParam5Starter = {(int)&SoundObj_PlayRowSound, 0};
SoundObjStarter sPlayStarSoundStarter = {(int)&PlayStarSound, 0};
SoundObjStarter sSoundObjParam6Starter = {(int)&SoundObj_PlayRowSound, 0};
SoundObjStarter sSoundObjParam4Starter = {(int)&SoundObj_PlayRowSoundLooped, 0};
SoundObjStarter sSoundObjParam3Starter = {(int)&SoundObj_PlayRowSound, 0};
SoundObjStarter sPlaySecretSoundStarter = {(int)&Sound::PlaySecretSound, 0};

SoundObjectCallback sSoundObjStartersByParam[7] = {
    *(SoundObjectCallback *)&sPlaySecretSoundStarter, *(SoundObjectCallback *)&sPlaySmallSecretSoundStarter,
    *(SoundObjectCallback *)&sPlayStarSoundStarter, *(SoundObjectCallback *)&sSoundObjParam3Starter,
    *(SoundObjectCallback *)&sSoundObjParam4Starter, *(SoundObjectCallback *)&sSoundObjParam5Starter,
    *(SoundObjectCallback *)&sSoundObjParam6Starter,
};

daSoundObj_c *daSoundObj_c_classInit() {
    return new daSoundObj_c();
}

int daSoundObj_c::InitResources()
{
    dActor_c *actor;
    int current;

    if (param1 > SOUND_OBJ_LAST_ROW)
        return 0;

    mSoundID = gSoundObjRows[param1].soundID;
    mVolume = gSoundObjRows[param1].volume;
    mCounterLimit = gSoundObjRows[param1].counterLimit;
    mLoop = gSoundObjRows[param1].loop;

    actor = 0;
    current = gSubSoundID;

    if (current == NCS_BGM_NAZO || current == NCS_BGM_HAPPY || current == NCS_BGM_STAR || current == NCS_BGM_DROPSTAR || current == NCS_BGM_VSDROPSTAR ||
        (current >= NCS_BGM_SLVSTAR1 && current <= NCS_BGM_SLVSTAR5) || current == NCS_BGM_VSCLEAR || current == NCS_BGM_CLEAR || current == NCS_BGM_FIRSTCAP || current == NCS_BGM_STAR)

    while (1) {
        actor = FindWithActorID(ACTOR_SOUND_OBJ, actor);
        if (actor == 0)
            break;
        if (actor != this) {
            actor->MarkForDestruction();
            Sound::PlaySub(current, SOUND_VOLUME_MAX, 0, FX32_CONST(127), 0);
        }
    }

    mCounter = 0;
    mAreaId = -1;
    return 1;
}

int daSoundObj_c::Behavior()
{
    SoundObjectCallbackOwner *owner = (SoundObjectCallbackOwner *)this;
    int done = (owner->*sSoundObjStartersByParam[param1])(&mCounter);
    if (done != 0 || mSoundID != gSubSoundID || (mCounter > SOUND_OBJ_MAX_QUIET_FRAMES && gSubVolume <= SOUND_VOLUME_MAX)) {
        MarkForDestruction();
        if (gSubSoundID != NCS_BGM_CLEAR) {
            Sound::PlaySub(gSubSoundID, SOUND_VOLUME_MAX, 0, FX32_CONST(127), 0);
        }
    }
    if (param1 != SOUND_OBJ_ROW_KEEP_ON_LOUD_MUSIC) {
        if (gMusicVolume < mVolume)
            mCounter = mCounterLimit;
    }
    return 1;
}

static const int kPoolDist = 0x8777;

int SoundObj_PlayRowSound(daSoundObj_c *self, u16 *counter) {
    if (*counter < self->mCounterLimit - SOUND_OBJ_FADE_OUT_FRAMES) {
        int vol = self->mVolume;
        Sound::PlaySub(self->mSoundID, vol, SOUND_VOLUME_MAX, (SOUND_VOLUME_MAX - vol) << 12, self->mLoop);
        *counter += 1;
    } else if (Sound::PlaySub(self->mSoundID, SOUND_VOLUME_MAX, 0, kPoolDist, self->mLoop)) {
        return 1;
    }
    return 0;
}

int SoundObj_PlayRowSoundLooped(daSoundObj_c *self, u16 *counter) {
    if (counter[0] < self->mCounterLimit) {
        int vol = self->mVolume;
        if (Sound::PlaySub(self->mSoundID, vol, SOUND_VOLUME_MAX, ((SOUND_VOLUME_MAX - vol) << 12) / SOUND_OBJ_LOOP_FADE_DIVISOR, 1) != 0)
            self->mCounterLimit = 1;
        counter[0]++;
    } else if (self->mCounterLimit == 0) {
        if (Sound::PlaySub(self->mSoundID, SOUND_VOLUME_MAX, 0, FX32_CONST(12.7), 1) != 0)
            return 1;
    }
    return 0;
}
