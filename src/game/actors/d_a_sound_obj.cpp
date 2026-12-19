//cpp
/**
 * The positional sound emitter (SOUND_OBJ), actor 0x167.
 *
 * One actor per sub-sound: the spawn param (0-6) picks a row of the
 * seven-entry sound table (sound ID, volume, counter limit, loop flag)
 * and a starter callback from the runtime-filled table at
 * sSoundObjStartersByParam. At most one instance runs: InitResources kills
 * any other SOUND_OBJ while the current sub-sound is a managed one.
 * Behavior re-runs the starter each frame; when it reports done, or
 * the sub-sound moved on, the actor destroys itself and restarts the
 * current sub-sound. While the music ducks below this sound's volume
 * the counter is held at its limit (every param but 6).
 *
 * Starter per param, from the seven {ptr,0} pairs this file copies into
 * sSoundObjStartersByParam: 0 PlaySecretSound, 1 PlaySmallSecretSound,
 * 2 PlayStarSound, 3/5/6 SoundObj_PlayRowSound, 4 SoundObj_PlayRowSoundLooped.
 * Slot 7 is unfilled, and row 7 of the sound table is the
 * _ZTV12daSoundObj_c header, so 7 is not a real param even though
 * InitResources only rejects above 7.
 *
 * daSoundObj_c_classInit is reconstructed (RTTI daSoundObj_c, SOUND_OBJ
 * registry). Retail does not store that spelling.
 *
 * Leftover: SoundObjectCallbackOwner stays a shadow: entries 0-2 of
 *   the callback table are arm9 Sound:: starters, not daSoundObj_c
 *   members, and the sinit fills the table as non-polymorphic {ptr,0}
 *   pairs, so the owner cannot be the polymorphic leaf.
 * Leftover: SoundObj_PlayRowSound/SoundObj_PlayRowSoundLooped keep their linker names; the
 *   cartridge spells no member for them and both are table entries.
 * Leftover: the file-level #pragma opt_loop_invariants off is
 *   load-bearing for the FindWithActorID loop (dropping it un-matches
 *   InitResources).
 * Leftover: g_profile_SOUND_OBJ is ov002 gap data outside this TU
 *   (S14), as is the sound table. The callback table is this file's.
 * Leftover: the data_* externs keep their linker spellings.
 *   gSubSoundID is the current sub-sound ID, owned by
 *   Sound::PlaySub (no verified name); MUSIC_VOLUME_LSL_12 and
 *   MESSAGE_SOUND_VOLUME_LSL_12 are in symbols/verified.tsv and
 *   renaming is symbols.txt.
 */

#include "daSoundObj_c.h"
#include "Sound.h"
#include "sound_data.h"

/* Actor ids, from symbols/actor_debug_names.tsv. */
#define ACTOR_SOUND_OBJ 359
#define SOUND_OBJ_LAST_ROW 7 /* gSoundObjRows has rows 0..7; param1 picks one */
#define SOUND_OBJ_ROW_KEEP_ON_LOUD_MUSIC 6 /* the one row that keeps playing when the music is louder than its volume */
#define SOUND_OBJ_MAX_QUIET_FRAMES 10 /* the object ends once mCounter passes this (with gSubVolume at or below the maximum) */
#define SOUND_OBJ_FADE_OUT_FRAMES 15 /* the row sound fades out over the last frames of its counter */
#define SOUND_OBJ_LOOP_FADE_DIVISOR 5 /* the looped row slows its fade-in by this divisor */

/* opt_loop_invariants is set once, for the whole file. The one loop in
   the file is InitResources' FindWithActorID walk, whose 0x167 and
   PlaySub constants the ROM loads inside the loop. With loop-invariant
   motion on they are hoisted into callee-saved registers: 0x15c, not
   0x14c. Re-measured: the loop as a goto back-edge is also
   0x15c. */
/* Kept: a do-while with the combined test, continue on actor == this, and
   gSubSoundID re-read in the PlaySub call are 0x160, 0x15c and 0x150 against 0x14c. */
#pragma opt_loop_invariants off

/* One row of the 0xc-stride sound table: the four members InitResources
 * loads, in table order. */
struct SoundObjRow {
    s32 soundID;
    s32 volume;
    u16 counterLimit;
    bool loop;
    u8 pad_0b;
};
typedef char SoundObjRow_size_must_be_0x0c[
    sizeof(SoundObjRow) == 0x0c ? 1 : -1];

/* The callback table's owner, kept a forward-declared shadow: the table's
   entries are heterogeneous starters, not members of one class (see the
   deslop Leftover above). */
struct SoundObjectCallbackOwner;

typedef int (SoundObjectCallbackOwner::*SoundObjectCallback)(u16 *);

extern "C" {
extern SoundObjRow gSoundObjRows[]; /* 7 rows; row 7 is the _ZTV12daSoundObj_c header */
extern int gSubSoundID;                   /* current sub-sound ID, owned by Sound::PlaySub */
extern int gMusicVolume;                  /* MUSIC_VOLUME_LSL_12 */
extern int gSubVolume;                    /* MESSAGE_SOUND_VOLUME_LSL_12 */
}

extern int PlayStarSound(dActor_c *actor, u16 *counter);
int SoundObj_PlayRowSound(daSoundObj_c *self, u16 *counter);
int SoundObj_PlayRowSoundLooped(daSoundObj_c *self, u16 *counter);

namespace Sound {
int PlaySecretSound(dActor_c *actor, u16 *counter);
int PlaySmallSecretSound(dActor_c *actor, u16 *counter);
}

/* {function, this-adjust} records. Retail stores the adjust as 0. The
   bss table is filled from these by the compiler's __sinit, in param order. */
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
    /* Kept: entries 0-2 are arm9 free functions, so no pointer-to-member constant names
       them; that needs Sound's starters to become members, which is class-identity work. */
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

    /* 0x21 is tested twice, first and last: both compares are in the ROM,
       and dropping the duplicate un-matches InitResources. */
    if (current == NCS_BGM_NAZO || current == NCS_BGM_HAPPY || current == NCS_BGM_STAR || current == NCS_BGM_DROPSTAR || current == NCS_BGM_VSDROPSTAR ||
        (current >= NCS_BGM_SLVSTAR1 && current <= NCS_BGM_SLVSTAR5) || current == NCS_BGM_VSCLEAR || current == NCS_BGM_CLEAR || current == NCS_BGM_FIRSTCAP || current == NCS_BGM_STAR)
    /* while(1)/break is the ROM's loop shape: for and
       assignment-in-condition forms both un-match InitResources. */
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

/* kPoolDist is the tree's existing spelling for this literal, not coined here:
   src/runtime/actor/d_actor.cpp (PlayStarSound and the two Sound::Play*SecretSound members) gives the same
   0x8777 the same name. Its sibling 0xcb33 in SoundObj_PlayRowSoundLooped has no such
   precedent and is left bare. */
static const int kPoolDist = 0x8777;

// leftover: member form DIFFs
int SoundObj_PlayRowSound(daSoundObj_c *self, u16 *counter) {
    /* The starter shape PlaySecretSound, PlaySmallSecretSound and
       PlayStarSound share: the pool fallback is an else-if, so the
       steady-state branch falls through to the one `return 0`. */
    if (*counter < self->mCounterLimit - SOUND_OBJ_FADE_OUT_FRAMES) {
        int vol = self->mVolume;
        Sound::PlaySub(self->mSoundID, vol, SOUND_VOLUME_MAX, (SOUND_VOLUME_MAX - vol) << 12, self->mLoop);
        *counter += 1;
    } else if (Sound::PlaySub(self->mSoundID, SOUND_VOLUME_MAX, 0, kPoolDist, self->mLoop)) {
        return 1;
    }
    return 0;
}

// leftover: member form DIFFs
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
