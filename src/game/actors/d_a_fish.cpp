//cpp
/* *
 * A school of fish (profile FISH).
 *
 * The placed actor is an invisible spawner. States 0..2 are its own:
 * when the player comes within 5000.0 it spawns 1..15 fish (param1's low
 * nibble) below the water line, then waits for the player to go beyond
 * 6000.0, then waits for the last of its fish to be gone. Each fish follows
 * its spawner by uniqueID and removes itself once the spawner is gone or
 * back in state 2.
 *
 * States 3..6 are a fish's. An ordinary fish (mVariant 0) idles in state 3,
 * turning to face the player until it comes close, then flees in state 4
 * until it is far enough away again. The wandering kinds (mVariant 1..3)
 * swim in state 5 on a random timer, and turn about in state 6 once the
 * timer runs out or they stray 250.0 from the spawner.
 *
 * FUNCTION ORDER IS THE REVERSE OF THE ROM'S -- mwccarm emits one .text
 * section per function in the reverse of source order.
 *
 * The seven state functions and the three spawner/fish helpers are
 * daFish_c members; ov100's static initializer
 * copies the handler pointer-to-members into sFishStates, which
 * Behavior calls through.
 *
 * What stays, and why:
 * - SharedFilePtr::filePtr is a void *, so LoadedBCA casts it to the
 *   BCA_File * SetAnim takes.
 * - gSaveBlock / gWaterHeight are the arm9 level-state words that
 *   carry the "has water" flag and the water height; neither is named yet.
 * - RandomState_Seed, Vec3_Sub and Vec3_Asr have no shared header, so they
 *   keep a local extern "C" block.
 */

/* Runtime asset handles resolved through the overlay 0 file table. */
enum d_a_fish_AssetId {
    ASSET_FISH_BMD = 0x0447,
    ASSET_FISH_A_BMD = 0x0448,
    ASSET_FISH_AB_SWIM_BCA = 0x0449,
    ASSET_FISH_B_BMD = 0x044a,
    ASSET_FISH_SWIM_BCA = 0x044b,
    ASSET_FISH_WAIT_BCA = 0x044c
};

#include "daFish_c.h"
#include "common.h"
#include "daPly_c.h"
#include "SharedFilePtr.h"
#include "Sound.h"
#include "math/Approach.h"
#include "math/CalcLib.h"
#include "math/MtxStack.h"
#include "LevelRng.h"
#include "SaveBlock.h"

/* daFish_c::mState, the index into sFishStates. */
#define STATE_WAIT_FOR_PLAYER 0
#define STATE_WAIT_PLAYER_AWAY 1
#define STATE_WAIT_SCHOOL_GONE 2
#define STATE_IDLE 3
#define STATE_FLEE 4
#define STATE_WANDER 5
#define STATE_TURN_ABOUT 6

#define FISH_MODEL_MASK 7 /* param1 bits 4..6 pick the model */
#define FISH_VARIANT_BIAS 2 /* model values 3 to 5 are school variants 1 to 3 */
#define FISH_NUM_MODEL_VALUES 6
#define FISH_VARIANT_SECOND 2
#define FISH_VARIANT_THIRD 3
#define FISH_POS_SHIFT 3
#define FISH_SCHOOL_SIZE_MASK 0xf /* param1's low nibble */
#define FISH_SPREAD_SMALL 320 /* units across which a small school is scattered */
#define FISH_SPREAD_LARGE 700
#define FISH_DEPTH_STEP 200 /* depth below the 100-unit offset, times a 12-bit random */
#define FISH_SPEED_RESET_FRAME 0xa
#define FISH_FLEE_SPEED_FRAME 20
#define FISH_WANDER_MIN_FRAMES 60

struct daFishState {
    void (daFish_c::*func)();
};

/* File-scope objects at the end of this file construct the six resource
 * handles (model files 0x447/0x448/0x44a, animation files 0x44b/0x44c/0x449)
 * and fill the seven-entry state table. mwcc emits __sinit_d_a_fish.cpp
 * from those definitions. */

extern AnimFile gFishWaitAnimationFile; /* the shared fish animation */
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

/* local extern: arm9 C helpers with no shared header yet. */
extern "C" {
void RandomState_Seed(s32 *value, s32 initial);
}

enum {
    kFishActorID = 0x158,
    kFleeSound = 0xc2,
};

/* The animation file a handle has loaded. */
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

/* Spawner state 0: wait for the player, then spawn the school. The legacy
   one-function source needed `#pragma opt_loop_invariants off`; the whole
   TU matches without it. */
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
        pos.y = (this->mSurfaceY - FX32_CONST(100)) - ((r >> 11 & 0xfff) * FISH_DEPTH_STEP); /* 12 random bits times 200: 0 to 200 units, in fx12 */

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

/* Spawner state 1: wait for the player to go beyond 6000.0. */
int daFish_c::StateWaitPlayerAway() {
    if (this->ClosestPlayer()) {
        int d = this->DistToCPlayer();
        if (d < FX32_CONST(6000))
            return d;
    }
    this->mState = STATE_WAIT_SCHOOL_GONE;
    return 2; /* returned after switching to STATE_WAIT_SCHOOL_GONE */
}

/* Spawner state 2: wait for the last fish to be gone. */
void daFish_c::StateWaitSchoolGone() {
    if (this->mNumFish == 0)
        this->mState = STATE_WAIT_FOR_PLAYER;
}

/* Fish state 3: idle, turning to face the player; flee once it is close. */
void daFish_c::StateIdle() {
    Vector3 d;
    int st = this->mStateTimer;
    if (st == 0) {
        unsigned r = RandomIntInternal(&gActorRng.value);
        this->mHorzSpeed = ((r >> 15) & 0x1fff) + FX32_CONST(3); /* 13 random bits plus 3 units: a speed of 3 to 5 units */
        r = RandomIntInternal(&gActorRng.value);
        this->mTriggerDist = ((r % 500) + 150) << 0xc; /* 150 to 649 units */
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

/* Fish state 4: flee from the player until far enough away. */
void daFish_c::StateFlee() {
    daPly_c *pl;
    Vector3 v;
    if (this->mStateTimer == 0) {
        this->mMaxSpeed = (RandomIntInternal(&gActorRng.value) & 0x3fff) + FX32_CONST(13); /* 14 random bits plus 13 units: a speed of 13 to 17 units */
        this->mTriggerDist =
            (((unsigned int)RandomIntInternal(&gActorRng.value) % 300) + 500) << 12; /* 500 to 799 units */
        this->mTurnSpeed = (RandomIntInternal(&gActorRng.value) & 0x3ff) + DEG(5.625); /* 10 random bits plus a 5.6 degree step */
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

/* Fish state 5: wander until the timer runs out or it strays too far. */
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

/* Fish state 6: turn about, then wander again once back in range. */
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
        (((unsigned)RandomIntInternal(&gActorRng.value) >> 15) & 0x1fff) + FX32_CONST(2); /* 13 random bits plus 2 units: a speed of 2 to 4 units */
    this->mAnmModel.speed = FX32_ONE;
    this->mWanderTimer = ((((unsigned)RandomIntInternal(&gActorRng.value) >> 15) & 0x7f) + FISH_WANDER_MIN_FRAMES); /* 60 to 187 frames */
    this->mState = STATE_WANDER;
}

/* Is the spawner back in its idle wait? Its fish leave when it is. */
int daFish_c::IsSpawnerIdle() {
    return this->mState == STATE_WAIT_SCHOOL_GONE;
}

/* Set up a fish its spawner has just created. */
void daFish_c::InitFromSpawner(u32 spawnerID) {
    this->mVertAccel = 0;
    this->mTerminalVelocity = -FX32_CONST(30);
    unsigned int r = RandomIntInternal(&gActorRng.value);
    int fc = this->mAnmModel.GetFrameCount();
    this->mAnmModel.currFrame = (unsigned short)(r % fc) << 12;
    this->mIsSpawner = 0;
    this->mSpawnerID = spawnerID;
    if (this->mVariant != 0) {
        this->mPrevAngle.y &= 0x8000; /* keeps only the half-turn bit of the heading */
        unsigned char v = this->mVariant;
        if (v == FISH_VARIANT_THIRD) {
            this->mPrevAngle.y += DEG(45);
        } else if (v == FISH_VARIANT_SECOND) {
            this->mPrevAngle.y += DEG(135);
        } else {
            this->mPrevAngle.y |= DEG(90);
        }
        this->mHorzSpeed =
            (((unsigned)RandomIntInternal(&gActorRng.value) >> 15) & 0x1fff) + FX32_CONST(2); /* 13 random bits plus 2 units: a speed of 2 to 4 units */
        this->mWanderTimer =
            ((((unsigned)RandomIntInternal(&gActorRng.value) >> 15) & 0x7f) + FISH_WANDER_MIN_FRAMES); /* 60 to 187 frames */
        this->mState = STATE_WANDER;
    } else {
        this->mState = STATE_IDLE;
    }
}

/* A fish is gone: one fewer for its spawner. */
void daFish_c::OnFishGone() {
    if (this->mNumFish != 0) {
        this->mNumFish--;
    }
}

/* NOT WRITTEN HERE ON PURPOSE. The inline destructor in the header
   emits D1 then D0 -- the cartridge's order -- and no D2. */

/* Static-init globals (was the handwritten __sinit_ov100_02147bc0 shard).
 * Definition order is the retail initializer's construction order: the
 * three model handles (files 0x447/0x448/0x44a), the three animation
 * handles (files 0x44b/0x44c/0x449), then the seven state records copied
 * from the ROM PMF constants. */
ModelFile gFishModelFile(ASSET_FISH_BMD);
ModelFile gFishAModelFile(ASSET_FISH_A_BMD);
ModelFile gFishBModelFile(ASSET_FISH_B_BMD);
AnimFile gFishSwimAnimationFile(ASSET_FISH_SWIM_BCA);
AnimFile gFishWaitAnimationFile(ASSET_FISH_WAIT_BCA);
AnimFile gFishAbSwimAnimationFile(ASSET_FISH_AB_SWIM_BCA);
/* StateWaitPlayerAway returns int. The table calls every handler as void. */
daFishState sFishStates[7] = {
    {&daFish_c::StateWaitForPlayer},  {(void(daFish_c::*)()) & daFish_c::StateWaitPlayerAway},
    {&daFish_c::StateWaitSchoolGone}, {&daFish_c::StateIdle},
    {&daFish_c::StateFlee},           {&daFish_c::StateWander},
    {&daFish_c::StateTurnAbout},
};
