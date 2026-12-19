enum d_a_fish_AssetId {
    ASSET_FISH_BMD = 0x0447,
    ASSET_FISH_A_BMD = 0x0448,
    ASSET_FISH_AB_SWIM_BCA = 0x0449,
    ASSET_FISH_B_BMD = 0x044a,
    ASSET_FISH_SWIM_BCA = 0x044b,
    ASSET_FISH_WAIT_BCA = 0x044c
};

#include "game/actors/object/fish.h"
#include "game/game_common.h"
#include "game/player/player_actor.h"
#include "engine/file/shared_file_ref.h"
#include "audio/sound_player.h"
#include "engine/math/approach_helpers.h"
#include "engine/math/calc.h"
#include "engine/math/matrix_stack.h"
#include "engine/math/course_random.h"
#include "engine/save/save_section.h"

#define STATE_WAIT_FOR_PLAYER 0
#define STATE_WAIT_PLAYER_AWAY 1
#define STATE_WAIT_SCHOOL_GONE 2
#define STATE_IDLE 3
#define STATE_FLEE 4
#define STATE_WANDER 5
#define STATE_TURN_ABOUT 6

#define FISH_MODEL_MASK 7
#define FISH_VARIANT_BIAS 2
#define FISH_NUM_MODEL_VALUES 6
#define FISH_VARIANT_SECOND 2
#define FISH_VARIANT_THIRD 3
#define FISH_POS_SHIFT 3
#define FISH_SCHOOL_SIZE_MASK 0xf
#define FISH_SPREAD_SMALL 320
#define FISH_SPREAD_LARGE 700
#define FISH_DEPTH_STEP 200
#define FISH_SPEED_RESET_FRAME 0xa
#define FISH_FLEE_SPEED_FRAME 20
#define FISH_WANDER_MIN_FRAMES 60

struct daFishState {
    void (daFish_c::*func)();
};

extern AnimFile gFishWaitAnimationFile;
extern ModelFile gFishModelFile;
extern ModelFile gFishAModelFile;
extern ModelFile gFishBModelFile;
extern AnimFile gFishSwimAnimationFile;
extern AnimFile gFishAbSwimAnimationFile;
extern SharedFilePtr *const sFishModelFiles[3] = {
    &gFishModelFile,
    &gFishAModelFile,
    &gFishBModelFile,
};
extern SharedFilePtr *const sFishSwimAnimationFiles[3] = {
    &gFishSwimAnimationFile,
    &gFishAbSwimAnimationFile,
    &gFishAbSwimAnimationFile,
};
extern daFishState sFishStates[];
extern int gWaterHeight;

extern "C" {
void RandomState_Seed(s32 *value, s32 initial);
}

enum {
    kFishActorID = 0x158,
    kFleeSound = 0xc2,
};

static inline BCA_File *LoadedBCA(SharedFilePtr *ptr) {
    return (BCA_File *)ptr->filePtr;
}

inline daFish_c::daFish_c() {
    RandomState_Seed(&mSeed, 1);
}

daFish_c *daFish_c_classInit() {
    return new daFish_c();
}

s32 daFish_c::InitResources() {
    u8 modelIndex;
    dExtFrameCtrl_c::LoadFile(gFishWaitAnimationFile);
    mModelIndex = (param1 >> 4) & FISH_MODEL_MASK;
    modelIndex = mModelIndex;
    if (modelIndex > FISH_VARIANT_BIAS) {
        if (modelIndex < FISH_NUM_MODEL_VALUES)
            mVariant = modelIndex - FISH_VARIANT_BIAS;
        mModelIndex = 0;
    }
    mAnmModel.SetFile(dExtSimpleModel_c::LoadFile(*sFishModelFiles[mModelIndex]), 1, -1);
    mAnmModel.SetAnim(dExtFrameCtrl_c::LoadFile(*sFishSwimAnimationFiles[mModelIndex]), ANIM_LOOP, FX32_ONE, 0);
    mIsSpawner = 1;
    mSpawnerID = uniqueID;
    mState = STATE_WAIT_FOR_PLAYER;
    mSurfaceY = mPos.y + FX32_CONST(200);
    mStateTimer = 0;
    return 1;
}

s32 daFish_c::Behavior() {
    Vector3 shiftedPos;
    daFish_c *spawner;
    if (mIsSpawner != 0) {
        (this->*sFishStates[mState].func)();
    } else {
        spawner = (daFish_c *)dActor_c::FindWithID(mSpawnerID);
        if (spawner == 0 || spawner->IsSpawnerIdle() != 0) {
            MarkForDestruction();
        } else {
            (this->*sFishStates[mState].func)();
            UpdatePos(0);
            mStateTimer++;
        }
        Vec3_Asr(&shiftedPos, &mPos, FISH_POS_SHIFT);
        Matrix4x3_FromTranslation(&gScratchMtx, shiftedPos.x, shiftedPos.y, shiftedPos.z);
        mAngle.y = mPrevAngle.y;
        Matrix4x3_ApplyInPlaceToRotationY(&gScratchMtx, mAngle.y);
        mAnmModel.mat4x3 = gScratchMtx;
        mAnmModel.Advance();
    }
    return 1;
}

s32 daFish_c::Render() {
    if (mIsSpawner == 0)
        mAnmModel.Render(0);
    return 1;
}

void daFish_c::OnPendingDestroy() {}

s32 daFish_c::CleanupResources() {
    daFish_c *spawner;
    gFishWaitAnimationFile.Release();
    sFishModelFiles[mModelIndex]->Release();
    sFishSwimAnimationFiles[mModelIndex]->Release();
    if (mIsSpawner == 0 && (spawner = (daFish_c *)dActor_c::FindWithID(mSpawnerID)) != 0)
        spawner->OnFishGone();
    return 1;
}

void daFish_c::StateWaitForPlayer() {
    Vector3 diff;
    Vector3 pos;
    int n;
    int i;
    unsigned int kind;
    daPly_c *player;

    player = this->ClosestPlayer();
    if (player == 0)
        return;

    Vec3_Sub(&diff, &this->mPos, &player->mPos);
    if (Vec3_HorzLen(&diff) >= FX32_CONST(5000))
        return;

    if (gSaveBlock.file.flags2 & FILE_FLAGS2_BASEMENT_WATER_DRAINED) {
        int lim = gWaterHeight - FX32_CONST(100);
        if (this->mSurfaceY > lim) {
            this->mSurfaceY = lim;
        }
    }

    n = this->param1 & FISH_SCHOOL_SIZE_MASK;
    Vector3_16 rot = this->mPrevAngle;
    this->mNumFish = 0;
    if (n < 1)
        n = 1;
    if (this->mVariant != 0) {
        kind = (this->mVariant + FISH_VARIANT_BIAS) << 4;
    } else {
        kind = this->mModelIndex;
    }

    for (i = 0; i < n; i++) {
        u32 r;
        if (this->mVariant != 0) {
            r = RandomIntInternal(&gActorRng.value);
            pos.x = this->mPos.x + ((r % FISH_SPREAD_SMALL) - FISH_SPREAD_SMALL / 2) * FX32_ONE;
            r = RandomIntInternal(&gActorRng.value);
            pos.z = this->mPos.z + ((r % FISH_SPREAD_SMALL) - FISH_SPREAD_SMALL / 2) * FX32_ONE;
        } else {
            r = RandomIntInternal(&gActorRng.value);
            pos.x = this->mPos.x + ((r % FISH_SPREAD_LARGE) - FISH_SPREAD_LARGE / 2) * FX32_ONE;
            r = RandomIntInternal(&gActorRng.value);
            pos.z = this->mPos.z + ((r % FISH_SPREAD_LARGE) - FISH_SPREAD_LARGE / 2) * FX32_ONE;
        }

        r = RandomIntInternal(&gActorRng.value);
        pos.y = (this->mSurfaceY - FX32_CONST(100)) - ((r >> 11 & 0xfff) * FISH_DEPTH_STEP);

        r = RandomIntInternal(&gActorRng.value);
        rot.y = rot.y + (s16)(r >> 16);

        {
            dActor_c *fish = dActor_c::Spawn(kFishActorID, kind, pos, &rot, this->mAreaId, -1);
            if (fish != 0) {
                ((daFish_c *)fish)->InitFromSpawner(this->uniqueID);
                this->mNumFish++;
            }
        }
    }

    this->mState = STATE_WAIT_PLAYER_AWAY;
}

int daFish_c::StateWaitPlayerAway() {
    if (this->ClosestPlayer()) {
        int d = this->DistToCPlayer();
        if (d < FX32_CONST(6000))
            return d;
    }
    this->mState = STATE_WAIT_SCHOOL_GONE;
    return 2;
}

void daFish_c::StateWaitSchoolGone() {
    if (this->mNumFish == 0)
        this->mState = STATE_WAIT_FOR_PLAYER;
}

void daFish_c::StateIdle() {
    Vector3 d;
    int st = this->mStateTimer;
    if (st == 0) {
        unsigned r = RandomIntInternal(&gActorRng.value);
        this->mHorzSpeed = ((r >> 15) & 0x1fff) + FX32_CONST(3);
        r = RandomIntInternal(&gActorRng.value);
        this->mTriggerDist = ((r % 500) + 150) << 0xc;
        this->mAnmModel.speed = FX32_CONST(2);
    } else if (st == FISH_SPEED_RESET_FRAME) {
        this->mAnmModel.speed = FX32_ONE;
    }

    daPly_c *p = this->ClosestPlayer();
    if (p) {
        s16 ang = Vec3_HorzAngle(&this->mPos, &p->mPos);
        if (ApproachLinear(this->mPrevAngle.y, ang, DEG(5.625)) != 0) {
            if (this->mModelIndex == 0) {
                this->mAnmModel.SetAnim((LoadedBCA(&gFishWaitAnimationFile)), ANIM_LOOP, FX32_ONE, 0);
            }
        }
        Vec3_Sub(&d, &this->mPos, &p->mPos);
        if (Vec3_HorzLen(&d) >= this->mTriggerDist)
            return;
        this->mStateTimer = -1;
        this->mState = STATE_FLEE;
        this->mAnmModel.SetAnim((LoadedBCA(sFishSwimAnimationFiles[this->mModelIndex])), ANIM_LOOP, FX32_ONE, 0);
    } else {
        this->mStateTimer = -1;
        this->mState = STATE_FLEE;
        this->mAnmModel.SetAnim((LoadedBCA(sFishSwimAnimationFiles[this->mModelIndex])), ANIM_LOOP, FX32_ONE, 0);
    }
}

void daFish_c::StateFlee() {
    daPly_c *pl;
    Vector3 v;
    if (this->mStateTimer == 0) {
        this->mMaxSpeed = (RandomIntInternal(&gActorRng.value) & 0x3fff) + FX32_CONST(13);
        this->mTriggerDist =
            (((unsigned int)RandomIntInternal(&gActorRng.value) % 300) + 500) << 12;
        this->mTurnSpeed = (RandomIntInternal(&gActorRng.value) & 0x3ff) + DEG(5.625);
        this->mAnmModel.speed = FX32_CONST(4);
    } else if (this->mStateTimer == FISH_FLEE_SPEED_FRAME) {
        this->mAnmModel.speed = FX32_ONE;
    }
    if (this->mHorzSpeed < this->mMaxSpeed) {
        this->mHorzSpeed += FX32_CONST(0.5);
    }
    pl = this->ClosestPlayer();
    if (pl == 0)
        return;
    ApproachLinear(this->mPrevAngle.y, Vec3_HorzAngle(&pl->mPos, &this->mPos), this->mTurnSpeed);
    Vec3_Sub(&v, &this->mPos, &pl->mPos);
    if (Vec3_HorzLen(&v) <= this->mTriggerDist)
        return;
    this->mStateTimer = -1;
    this->mState = STATE_IDLE;
    PlayBank3SoundAt(kFleeSound, &this->mCamSpacePos);
}

void daFish_c::StateWander() {
    Vector3 v;
    dActor_c *spawner = dActor_c::FindWithID(this->mSpawnerID);
    Vec3_Sub(&v, &this->mPos, &spawner->mPos);
    if (DecIfAbove0_Byte(&this->mWanderTimer) != 0) {
        if (Vec3_HorzLen(&v) < FX32_CONST(250))
            return;
    }
    this->mTurnSpeed = DEG(11.25);
    this->mTargetAngle = this->mPrevAngle.y + DEG(180);
    this->mAnmModel.speed = FX32_CONST(2);
    this->mState = STATE_TURN_ABOUT;
}

void daFish_c::StateTurnAbout() {
    Vector3 v;
    if (!ApproachLinear(this->mPrevAngle.y, this->mTargetAngle, this->mTurnSpeed))
        return;
    {
        dActor_c *spawner = dActor_c::FindWithID(this->mSpawnerID);
        Vec3_Sub(&v, &this->mPos, &spawner->mPos);
    }
    if (Vec3_HorzLen(&v) >= FX32_CONST(250))
        return;
    this->mHorzSpeed =
        (((unsigned)RandomIntInternal(&gActorRng.value) >> 15) & 0x1fff) + FX32_CONST(2);
    this->mAnmModel.speed = FX32_ONE;
    this->mWanderTimer = ((((unsigned)RandomIntInternal(&gActorRng.value) >> 15) & 0x7f) + FISH_WANDER_MIN_FRAMES);
    this->mState = STATE_WANDER;
}

int daFish_c::IsSpawnerIdle() {
    return this->mState == STATE_WAIT_SCHOOL_GONE;
}

void daFish_c::InitFromSpawner(u32 spawnerID) {
    this->mVertAccel = 0;
    this->mTerminalVelocity = -FX32_CONST(30);
    unsigned int r = RandomIntInternal(&gActorRng.value);
    int fc = this->mAnmModel.GetFrameCount();
    this->mAnmModel.currFrame = (unsigned short)(r % fc) << 12;
    this->mIsSpawner = 0;
    this->mSpawnerID = spawnerID;
    if (this->mVariant != 0) {
        this->mPrevAngle.y &= 0x8000;
        unsigned char v = this->mVariant;
        if (v == FISH_VARIANT_THIRD) {
            this->mPrevAngle.y += DEG(45);
        } else if (v == FISH_VARIANT_SECOND) {
            this->mPrevAngle.y += DEG(135);
        } else {
            this->mPrevAngle.y |= DEG(90);
        }
        this->mHorzSpeed =
            (((unsigned)RandomIntInternal(&gActorRng.value) >> 15) & 0x1fff) + FX32_CONST(2);
        this->mWanderTimer =
            ((((unsigned)RandomIntInternal(&gActorRng.value) >> 15) & 0x7f) + FISH_WANDER_MIN_FRAMES);
        this->mState = STATE_WANDER;
    } else {
        this->mState = STATE_IDLE;
    }
}

void daFish_c::OnFishGone() {
    if (this->mNumFish != 0) {
        this->mNumFish--;
    }
}

ModelFile gFishModelFile(ASSET_FISH_BMD);
ModelFile gFishAModelFile(ASSET_FISH_A_BMD);
ModelFile gFishBModelFile(ASSET_FISH_B_BMD);
AnimFile gFishSwimAnimationFile(ASSET_FISH_SWIM_BCA);
AnimFile gFishWaitAnimationFile(ASSET_FISH_WAIT_BCA);
AnimFile gFishAbSwimAnimationFile(ASSET_FISH_AB_SWIM_BCA);
daFishState sFishStates[7] = {
    {&daFish_c::StateWaitForPlayer},  {(void(daFish_c::*)()) & daFish_c::StateWaitPlayerAway},
    {&daFish_c::StateWaitSchoolGone}, {&daFish_c::StateIdle},
    {&daFish_c::StateFlee},           {&daFish_c::StateWander},
    {&daFish_c::StateTurnAbout},
};
