//cpp
// Timed floor switches and the switch which reveals a star.
//
// The state handlers and their helpers are daObjSwitch_c members, and the
// .data records store {init, exec} pointer-to-member pairs
// over them (sSwitchStates). Reverse source order preserves the retail
// text order.
//
// The unit spans ov002, 24 functions. The run
// ends with OnStoodOn, the collision callback StoodOnCallback that
// InitResources installs, and the two registry factories (STAR_SWITCH, then
// HANSWITCH). They are the highest-address .text, so they sit at the top of
// the file.
//
// leftovers:
//   - The daStar_c fields at +0x438/+0x440 and mStarID are unnamed upstream;
//     the int*/unk_ puns stay until daStar_c.h names them.
/* Runtime asset handles resolved through the overlay 0 file table. */
enum daObjSwitch_c_AssetId {
    ASSET_OBJ_BOX_SWITCH_BMD = 0x045c,
    ASSET_OBJ_BOX_SWITCH_KCL = 0x045d,
    ASSET_OBJ_STAR_SWITCH_BMD = 0x048f,
    ASSET_OBJ_STAR_SWITCH_KCL = 0x0490
};

#include "common.h"
#include "daObjSwitch_c.h"
#include "daPly_c.h"
#include "SharedFilePtr.h"
#include "Sound.h"
#include "daStar_c.h"
#include "nitro/fx/fx.h"
#include "nitro/fx/fx_cp.h"
#include "math/CalcLib.h"
#include "sound_data.h"
#include "Sublevel.h"

/* Timer lengths and thresholds, named after the function and the timer member they belong to. */
#define OBJ_SWITCH_INIT_RESOURCES_PRESS_TIMER_FRAMES 5
#define OBJ_SWITCH_RESET_TIMERS_PRESS_TIMER_FRAMES 5
#define OBJ_SWITCH_STATE_IDLE_INIT_PRESS_TIMER_FRAMES 5
#define OBJ_SWITCH_STATE_IDLE_MAIN_PRESS_TIMER_FRAMES 5
#define OBJ_SWITCH_STATE_PRESSED_MAIN_TIMER_FRAMES_LIMIT 3
#define OBJ_SWITCH_STATE_TICKING_INIT_PRESS_TIMER_FRAMES 5
#define OBJ_SWITCH_STATE_UNPRESSED_MAIN_TIMER_FRAMES_LIMIT 3

/* Fields of the spawn parameters (param1 etc.), named after the member each one fills. */
#define OBJ_SWITCH_TIME_LIMIT_PARAM_SHIFT 8
#define OBJ_SWITCH_TIME_LIMIT_PARAM_MASK 0xff
#define OBJ_SWITCH_SWITCH_TYPE_PARAM_MASK 3
#define OBJ_SWITCH_EVENT_BIT_PARAM_SHIFT 3
#define OBJ_SWITCH_EVENT_BIT_PARAM_MASK 15

/* Scale handed to the mesh collider's SetFile: 0x199 / 4096, a little under 0.1. */
#define OBJ_SWITCH_CLSN_SCALE 0x199

#define OBJ_SWITCH_TIME_LIMIT_UNSET 0xff /* param1's time-limit byte meaning "none given" (0 does too) */
#define OBJ_SWITCH_DEFAULT_TIME_LIMIT 400 /* frames of the star switch's countdown when none is given */
#define OBJ_SWITCH_TIME_LIMIT_UNIT 10 /* the time-limit byte counts tens of frames */
#define OBJ_SWITCH_SCALE_X 1 /* ScaleOverTime axis mask bits */
#define OBJ_SWITCH_SCALE_Y 2
#define OBJ_SWITCH_SCALE_Z 4
#define OBJ_SWITCH_SCALE_INSTANT_FRAMES 1 /* ScaleOverTime frames: snaps in one frame */
#define OBJ_SWITCH_SCALE_ANIM_FRAMES 3 /* ... or over three frames */
#define OBJ_SWITCH_MUSIC_DUCKED SOUND_VOLUME_HALF /* mMusicVolume while the countdown runs */
#define OBJ_SWITCH_MUSIC_NORMAL SOUND_VOLUME_MAX /* ... and when it is not */
#define OBJ_SWITCH_MUSIC_RESTORE_RATE 0x64cc /* ChangeMusicVolume rate used when the volume goes back to normal (~6.3) */
#define OBJ_SWITCH_MUSIC_DUCK_RATE 0xc999 /* ChangeMusicVolume rate used when the countdown ducks it (~12.6) */
#define OBJ_SWITCH_FAST_TICK_FRAMES 45 /* the countdown ticks fast when this many frames or fewer remain */

/* Actor IDs, named after the ROM debug name of their profile. */
enum daObjSwitch_c_ActorId {
    ACTOR_HANSWITCH = 11,
    ACTOR_STAR_SWITCH = 12,
    ACTOR_STAR = 178,
    ACTOR_PLAYER = 191,
};

namespace Event { int ClearBit(unsigned int bit); void SetBit(unsigned int bit); }

extern "C" {
extern u32 gNextActorUpdateMask;
extern signed char gCurrentSublevel;
extern ModelFile gStarBoxModelFile;
extern daObjSwitch_c::Resources gSwitchResources[];
extern daObjSwitch_c::StateEntry sSwitchStates[];

/* mState: the row of sSwitchStates. */
/* mSwitchType (param1 & 3 for a box switch): PERMANENT stays pressed, HOLD
 * pops back up when the player steps off, STAR is the timed star switch. */
#define SWITCH_TYPE_PERMANENT 0
#define SWITCH_TYPE_HOLD 1
#define SWITCH_TYPE_STAR 2

enum daObjSwitch_c_State {
    SWITCH_STATE_IDLE = 0,
    SWITCH_STATE_PRESSED = 1,
    SWITCH_STATE_TICKING = 2,
    SWITCH_STATE_UNPRESSED = 3,
    SWITCH_STATE_EXPIRED = 4,
};
extern ModelFile gObjBoxSwitchModelFile;
extern ClsnFile gObjBoxSwitchCollisionFile;
extern ModelFile gObjStarSwitchModelFile;
extern ClsnFile gObjStarSwitchCollisionFile;
// local extern: the actual free definition accepts a scalar scale. The
// genuine member call changes InitResources under 2004/b56; see the
// committed experiment.
extern void hold_d_a_obj_switch(void *self, void *file, const Matrix4x3 *matrix, int scale,
                                s16 angle, void *clps);
int PlayBank2IfNotActive(int handle, int sound, short arg);
}
unsigned char IsAreaShowing(int area);
void LoadSilverStarAndNumber();
void UnloadSilverStarAndNumber();

/* Actor ID 0xc is STAR_SWITCH (the other profile this class serves is
   HANSWITCH); 0xbf is PLAYER. These int-returning predicates are what make
   the ROM materialize 0/1 before testing it. */
static inline int IsStarSwitch(dActor_c *actor) {
    return actor->actorID == ACTOR_STAR_SWITCH;
}

static inline int IsPlayerActor(dActor_c *actor) {
    return actor->actorID == ACTOR_PLAYER;
}

/* Reconstructed source-style name: SM64DS proves daObjSwitch_c through RTTI,
 * allocation size, vtable identity, and the HANSWITCH registry profile;
 * later EAD lineage supplies classInit. Exact original spelling is not
 * preserved. Historical alias: ExclamationSwitch_Spawn.
 *
 * `new daObjSwitch_c` is the whole sequence the loose factory spelled by
 * hand: fBase_c::operator new(0x354), dBgActor_c's base constructor, then
 * the vptr store. */
daObjSwitch_c *daObjSwitch_c_classInit_HANSWITCH(void) {
    return new daObjSwitch_c;
}

/* Reconstructed source-style name: SM64DS proves daObjSwitch_c through RTTI,
 * allocation size, vtable identity, and the STAR_SWITCH registry profile;
 * later EAD lineage supplies classInit. Exact original spelling is not
 * preserved. Historical alias: StarSwitch_Spawn. */
daObjSwitch_c *daObjSwitch_c_classInit_STAR_SWITCH(void) {
    return new daObjSwitch_c;
}

/* The collision callback InitResources installs in mMeshCollider's slot. The
 * slot passes three arguments; OnStoodOn wants the last two.
 * long_calls keeps the pooled absolute tail call. */
#pragma push
#pragma long_calls on
void daObjSwitch_c::StoodOnCallback(dBgW *collider, dActor_c *owner, dActor_c *other) {
    static_cast<daObjSwitch_c *>(owner)->OnStoodOn(other);
}
#pragma pop

/* The player (actor 0xbf) stepped on the switch: raise mPlayerNearby, which
 * the press states read. Underwater, only a metal or mega player is heavy
 * enough, and the player must be within 0x98 units of the switch. */
void daObjSwitch_c::OnStoodOn(dActor_c *other) {
    daPly_c *player = static_cast<daPly_c *>(other);
    if (!IsPlayerActor(other))
        return;
    if (player->mIsUnderwater != 0) {
        if (player->mIsMetal == 0) {
            if (player->mIsMega == 0) return;
        }
    }
    if (Vec3_Dist(&mPos, &other->mPos) < FX32_CONST(152))
        mPlayerNearby = 1;
}

int daObjSwitch_c::InitResources()
{
    u8 idx;
    void *f;

    mDrawScale.x = FX32_ONE;
    mDrawScale.y = FX32_ONE;
    mDrawScale.z = FX32_ONE;
    mTargetActorID = 0;
    mTargetActor = 0;
    mHomeAreaId = mAreaId;

    if (IsStarSwitch(this)) {
        mFlags |= ACTOR_UPDATE_MASK_STAR_CUTSCENE;
        mSwitchType = SWITCH_TYPE_STAR;
        mStarID = param1;
        if (mStarID == STAR_ID_NONE)
            mStarID = 0;
        mTimeLimit = (param1 >> OBJ_SWITCH_TIME_LIMIT_PARAM_SHIFT) & OBJ_SWITCH_TIME_LIMIT_PARAM_MASK;
        LoadSilverStarAndNumber();
        dExtSimpleModel_c::LoadFile(gStarBoxModelFile);
        mResourceIdx = 1;
    } else {
        mSwitchType = param1 & OBJ_SWITCH_SWITCH_TYPE_PARAM_MASK;
        mEventBit = (param1 >> OBJ_SWITCH_EVENT_BIT_PARAM_SHIFT) & OBJ_SWITCH_EVENT_BIT_PARAM_MASK;
        mTimeLimit = (param1 >> OBJ_SWITCH_TIME_LIMIT_PARAM_SHIFT) & OBJ_SWITCH_TIME_LIMIT_PARAM_MASK;
        Event::ClearBit(mEventBit);
        mResourceIdx = 0;
    }

    idx = mResourceIdx;
    f = dExtSimpleModel_c::LoadFile(*gSwitchResources[idx].model);
    mModel.SetFile((BMD_File *)f, 1, -1);
    UpdateModelPosAndRotY();
    UpdateClsnMatrix();

    idx = mResourceIdx;
    f = dBgW_Kc::LoadFile(*gSwitchResources[idx].collision);
    mMeshCollider.SetFile((KCL_File *)(f), mClsnMat, OBJ_SWITCH_CLSN_SCALE, mAngle.y,
                          *gSwitchResources[idx].clps);

    mMeshCollider.SetStoodOnCallback(&StoodOnCallback);

    {
        u16 h = mTimeLimit;
        if (h == OBJ_SWITCH_TIME_LIMIT_UNSET || h == 0)
            mTimeLimit = OBJ_SWITCH_DEFAULT_TIME_LIMIT;
        else
            mTimeLimit *= OBJ_SWITCH_TIME_LIMIT_UNIT;
    }
    mPressTimer = OBJ_SWITCH_INIT_RESOURCES_PRESS_TIMER_FRAMES;
    mPos.y += FX32_CONST(5);
    mMusicFadeDone = 1;
    return 1;
}

int daObjSwitch_c::Behavior()
{
    dActor_c *a;
    int id344;
    int v;

    if (IsAreaShowing(mHomeAreaId) == 0) {
        mAreaId = mHomeAreaId;
        mTimer = 1;
        ScaleOverTime(OBJ_SWITCH_SCALE_Y, OBJ_SWITCH_SCALE_INSTANT_FRAMES, FX32_CONST(0.2), FX32_ONE);
        SetState(SWITCH_STATE_IDLE);
        a = dActor_c::FindWithID(mTargetActorID);
        if (a != 0) {
            static_cast<daStar_c *>(a)->ResetAppearance();
        }
    }

    if (IsStarSwitch(this)) {
        if (FindTargetStar() != 0) {
            a = dActor_c::FindWithID(mTargetActorID);
            if (a != 0) {
                mTargetActor = a;
            }
        }
    }

    if (IsStarSwitch(this)) {
        id344 = mTargetActorID;
        if (id344 == 0) {
            ScaleOverTime(OBJ_SWITCH_SCALE_Y, OBJ_SWITCH_SCALE_ANIM_FRAMES, FX32_CONST(0.2), FX32_ONE);
            UpdateModelPosAndRotY();
            if (IsClsnInRange(0, 0) != 0) {
                UpdateClsnMatrix();
            }
            return 1;
        }
        if (dActor_c::FindWithID(id344) == 0) {
            mTargetActorID = 0;
            mAreaId = mHomeAreaId;
            return 1;
        }
    }

    if ((gNextActorUpdateMask & ACTOR_UPDATE_MASK_STAR_CUTSCENE) == 0) {
        mTimer++;
    }
    CallStateBehavior();
    UpdateModelPosAndRotY();
    if (IsClsnInRange(0, 0) != 0) {
        UpdateClsnMatrix();
    }

    if (mSwitchType == SWITCH_TYPE_STAR) {
        if (mMusicFadeDone == 0) {
            v = mMusicVolume;
            if (v != OBJ_SWITCH_MUSIC_DUCKED) {
                if (v == OBJ_SWITCH_MUSIC_NORMAL) {
                    if ((gNextActorUpdateMask & ACTOR_UPDATE_MASK_STAR_CUTSCENE) == 0) {
                        mMusicFadeDone = Sound::ChangeMusicVolume(v, OBJ_SWITCH_MUSIC_RESTORE_RATE);
                    }
                }
            } else {
                mMusicFadeDone = Sound::ChangeMusicVolume(v, OBJ_SWITCH_MUSIC_DUCK_RATE);
            }
        }
    }

    mPlayerNearby = 0;
    return 1;
}

int daObjSwitch_c::Render()
{
    mModel.Render(&mDrawScale);
    return 1;
}

int daObjSwitch_c::CleanupResources()
{
    if (mMeshCollider.IsEnabled()) {
        mMeshCollider.Disable();
    }
    gSwitchResources[mResourceIdx].model->Release();
    gSwitchResources[mResourceIdx].collision->Release();
    if (IsStarSwitch(this)) {
        UnloadSilverStarAndNumber();
        gStarBoxModelFile.Release();
    }
    return 1;
}

void daObjSwitch_c::CallStateBehavior() {
    int state = mState;
    (this->*sSwitchStates[state].exec)();
}

void daObjSwitch_c::SetState(int nextState) {
    mState = nextState;
    int state = mState;
    (this->*sSwitchStates[state].init)();
}

void daObjSwitch_c::ResetTimers() {
    mTimer = 0;
    mPressTimer = OBJ_SWITCH_RESET_TIMERS_PRESS_TIMER_FRAMES;
}

void daObjSwitch_c::StateIdleInit() {
    int ok = 1;
    dActor_c *p;
    mTimer = 0;
    mPressTimer = OBJ_SWITCH_STATE_IDLE_INIT_PRESS_TIMER_FRAMES;
    mMusicFadeDone = 0;
    p = dActor_c::FindWithActorID(ACTOR_HANSWITCH, 0);
    while (p != 0) {
        if (p != this) {
            if (static_cast<daObjSwitch_c *>(p)->mState != SWITCH_STATE_IDLE) ok = 0;
        }
        p = dActor_c::FindWithActorID(ACTOR_HANSWITCH, p);
    }
    if (ok != 0) {
        p = dActor_c::FindWithActorID(ACTOR_STAR_SWITCH, 0);
        while (p != 0) {
            if (p != this) {
                if (static_cast<daObjSwitch_c *>(p)->mState != SWITCH_STATE_IDLE) ok = 0;
            }
            p = dActor_c::FindWithActorID(ACTOR_STAR_SWITCH, p);
        }
    }
    if (ok != 0)
        mMusicVolume = OBJ_SWITCH_MUSIC_NORMAL;
}

void daObjSwitch_c::StateIdleMain() {
    if (mPlayerNearby) {
        if (DecIfAbove0_Byte(&mPressTimer) != 0) return;
        SetState(SWITCH_STATE_PRESSED);
        return;
    }
    mPressTimer = OBJ_SWITCH_STATE_IDLE_MAIN_PRESS_TIMER_FRAMES;
}

void daObjSwitch_c::StatePressedMain() {
    ScaleOverTime(OBJ_SWITCH_SCALE_Y, OBJ_SWITCH_SCALE_ANIM_FRAMES, FX32_ONE, FX32_CONST(0.2));
    if (mTimer != OBJ_SWITCH_STATE_PRESSED_MAIN_TIMER_FRAMES_LIMIT) return;
    Sound::PlayBank3(NCS_SE_SCT_RAFTSWITCH, mCamSpacePos);
    if (IsStarSwitch(this)) {
        dActor_c *p = mTargetActor;
        if (p != 0) {
            static_cast<daStar_c *>(p)->SetSwitchState(1);
            mAreaId = -1;
        }
    } else {
        if (gCurrentSublevel == SUBLEVEL_CAVE && mPos.x == -FX32_CONST(320)) {
            SpawnSoundObj(0);
        }
        Event::SetBit(mEventBit);
    }
    SetState(SWITCH_STATE_TICKING);
}

void daObjSwitch_c::StateTickingInit() {
    mTimer = 0;
    mPressTimer = OBJ_SWITCH_STATE_TICKING_INIT_PRESS_TIMER_FRAMES;
    mMusicFadeDone = 0;
    mMusicVolume = OBJ_SWITCH_MUSIC_DUCKED;
}

void daObjSwitch_c::StateTickingMain() {
    int diff;
    if (mSwitchType == SWITCH_TYPE_PERMANENT) return;
    if (mSwitchType == SWITCH_TYPE_HOLD) {
        if (mPlayerNearby == 0) {
            SetState(SWITCH_STATE_UNPRESSED);
            return;
        }
    }
    diff = mTimeLimit - mTimer;
    if (!(gNextActorUpdateMask & ACTOR_UPDATE_MASK_STAR_CUTSCENE)) {
        if (diff == OBJ_SWITCH_FAST_TICK_FRAMES) {
            mTickSoundHandle = 0;
        } else if (diff < OBJ_SWITCH_FAST_TICK_FRAMES) {
            mTickSoundHandle = PlayBank2IfNotActive(mTickSoundHandle, NCS_SE_SYS_TIMER_FAST, 0);
        } else {
            mTickSoundHandle = PlayBank2IfNotActive(mTickSoundHandle, NCS_SE_SYS_TIMER_SLOW, 0);
        }
    }
    if (mTimer > mTimeLimit) {
        SetState(SWITCH_STATE_EXPIRED);
        return;
    }
    if (mTargetActor == 0) return;
    if (static_cast<daStar_c *>(mTargetActor)->mState != daStar_c::STATE_COLLECT_BEGIN) return;
    SetState(SWITCH_STATE_EXPIRED);
}

void daObjSwitch_c::StateUnpressedMain() {
    ScaleOverTime(OBJ_SWITCH_SCALE_Y, OBJ_SWITCH_SCALE_ANIM_FRAMES, FX32_CONST(0.2), FX32_ONE);
    if (mTimer != OBJ_SWITCH_STATE_UNPRESSED_MAIN_TIMER_FRAMES_LIMIT) return;
    Sound::PlayBank3(NCS_SE_SCT_RAFTSWITCH, mCamSpacePos);
    if (IsStarSwitch(this)) {
        dActor_c *p = mTargetActor;
        if (p != 0 && static_cast<daStar_c *>(p)->mPlayer == 0) {
            static_cast<daStar_c *>(p)->SetSwitchState(0);
        }
        mAreaId = mHomeAreaId;
    } else {
        Event::ClearBit(mEventBit);
    }
    SetState(SWITCH_STATE_IDLE);
}

void daObjSwitch_c::StateExpiredMain() {
    if (!IsStarSwitch(this))
        Event::ClearBit(mEventBit);
    SetState(SWITCH_STATE_UNPRESSED);
}

void daObjSwitch_c::ScaleOverTime(int mask, fx32 frames, fx32 base, fx32 target) {
    fx32 d = FX_Div((fx32)mTimer, frames);
    fx32 diff = target - base;
    fx32 e = FX_MUL(diff, d);
    fx32 v = base + FX_Div(e, FX32_ONE);
    fx32 h = FX_MUL(v, FX32_CONST(60));
    mDisplacementY = FX32_CONST(60) - h;
    if (mask & OBJ_SWITCH_SCALE_X) mDrawScale.x = v;
    if (mask & OBJ_SWITCH_SCALE_Y) mDrawScale.y = v;
    if (mask & OBJ_SWITCH_SCALE_Z) mDrawScale.z = v;
}

void daObjSwitch_c::OnGroundPounded(dActor_c &other)
{
    if (mState != SWITCH_STATE_IDLE) return;
    SetState(SWITCH_STATE_PRESSED);
}

void daObjSwitch_c::UpdateClsnMatrix() {
    mClsnMat = mModel.mat4x3;
    mClsnMat.t.x = mPos.x;
    mClsnMat.t.y = mPos.y - mDisplacementY;
    mClsnMat.t.z = mPos.z;
    mMeshCollider.Transform(mClsnMat, mAngle.y);
}

int daObjSwitch_c::FindTargetStar() {
    dActor_c *star;
    if (mTargetActorID) return 0;
    star = dActor_c::FindWithActorID(ACTOR_STAR, 0);
    while (star) {
        if (mStarID == static_cast<daStar_c *>(star)->mStarID) {
            mTargetActorID = star->uniqueID;
            return 1;
        }
        star = dActor_c::FindWithActorID(ACTOR_STAR, star);
    }
    return 0;
}

/* The four file-scope handles, by Resources entry at gSwitchResources:
 *   dfd4/dfc4  entry 0's model and collision (files 0x45c, 0x45d)
 *   dfcc/dfbc  entry 1's model and collision (files 0x48f, 0x490)
 * Their constructors and the destructor registrations make mwcc emit this TU's
 * static initializer; the five-entry state table adds the ten
 * pointer-to-member copies it performs afterwards. */
ModelFile gObjBoxSwitchModelFile(ASSET_OBJ_BOX_SWITCH_BMD);
ClsnFile gObjBoxSwitchCollisionFile(ASSET_OBJ_BOX_SWITCH_KCL);
ModelFile gObjStarSwitchModelFile(ASSET_OBJ_STAR_SWITCH_BMD);
ClsnFile gObjStarSwitchCollisionFile(ASSET_OBJ_STAR_SWITCH_KCL);

daObjSwitch_c::StateEntry sSwitchStates[5] = {
    {&daObjSwitch_c::StateIdleInit, &daObjSwitch_c::StateIdleMain},
    {&daObjSwitch_c::ResetTimers, &daObjSwitch_c::StatePressedMain},
    {&daObjSwitch_c::StateTickingInit, &daObjSwitch_c::StateTickingMain},
    {&daObjSwitch_c::ResetTimers, &daObjSwitch_c::StateUnpressedMain},
    {&daObjSwitch_c::ResetTimers, &daObjSwitch_c::StateExpiredMain},
};
