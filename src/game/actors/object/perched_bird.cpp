#pragma defer_codegen off
#include "game/actors/object/perched_bird.h"
#include "game/game_common.h"
#include "game/player/player_actor.h"
#include "engine/file/shared_file_ref.h"
#include "audio/sound_player.h"
#include "nitro/fx/fx_types.h"
#include "nitro/fx/fx_trigonometry.h"
#include "engine/math/approach_helpers.h"
#include "engine/math/matrix_stack.h"
#include "engine/math/calc.h"
#include "msl/msl_core.h"
#include "engine/math/course_random.h"
#include "audio/sound_ids.h"

#define S_BIRD_N_PARAM_MASK 0xf

#define S_BIRD_POS_SHIFT 3

#define S_BIRD_SHADOW_ALPHA 15
#define S_BIRD_TARGET_Z -FX32_CONST(3990)
#define S_BIRD_TARGET_PITCH_Y -FX32_CONST(10000)
#define S_BIRD_FOLLOW_DIST_DIVISOR 25
#define S_BIRD_PITCH_STEP 0x8c
#define S_BIRD_YAW_STEP 0x320
#define S_BIRD_BANK_STEP 0x258
#define S_BIRD_MAX_BANK DEG(67.5)
#define S_BIRD_FOLLOWER_PARAM 0x10
#define S_BIRD_PITCH_BASE 5000
#define S_BIRD_PITCH_RANGE 4000
#define S_BIRD_SCATTER_RANGE 400
#define S_BIRD_SCATTER_OFFSET 160

#define MFLAG_THINK_WHILE_INVISIBLE 0x10000

#define ACTOR_SBIRD 343

#define SBIRD_STATE_SPAWN_FLOCK 0
#define SBIRD_STATE_WAIT_FOR_PLAYER 1
#define SBIRD_STATE_LAUNCH_FLOCK 2
#define SBIRD_STATE_FLY 3

typedef void (daSBird_c::*BirdState)();

struct SBirdStateTable {
    BirdState slots[4];

    SBirdStateTable() {
        slots[0] = &daSBird_c::StateSpawnFlock;
        slots[1] = &daSBird_c::StateWaitForPlayer;
        slots[2] = &daSBird_c::StateLaunchFlock;
        slots[3] = &daSBird_c::StateFly;
    }
};

extern SBirdStateTable sSBirdStates;

static inline u32 Random() {
    return RandomIntInternal(&gActorRng.value);
}

daSBird_c::~daSBird_c() {}

void daSBird_c::AttachToLeader(int ownerID) {
    mIsLeader = 0;
    mOwnerID = ownerID;
}

void daSBird_c::StateFly() {
    UpdatePos(0);
    dActor_c *owner = dActor_c::FindWithID(mOwnerID);
    if (owner == 0 || owner->mPos.y > FX32_CONST(3000)) {
        MarkForDestruction();
        return;
    }

    Vector3 diff;
    if (mIsLeader) {
        Vector3 d1;
        Vec3_Sub(&d1, &mTargetPos, &mPos);
        diff = d1;
        s32 hl = Vec3_HorzLen(&diff);
        mTargetPitch = cstd::atan2(hl, mPos.y + S_BIRD_TARGET_PITCH_Y);
        mTargetYaw = cstd::atan2(diff.z, diff.x);
    } else {
        Vector3 d2;
        Vec3_Sub(&d2, &owner->mPos, &mPos);
        diff = d2;
        s32 hl = Vec3_HorzLen(&diff);
        mTargetPitch = cstd::atan2(hl, -diff.y);
        mTargetYaw = cstd::atan2(diff.z, diff.x);
        mFlySpeed = VEC_Mag(&diff) / S_BIRD_FOLLOW_DIST_DIVISOR + FX32_CONST(20);
    }

    ApproachLinear(mPrevAngle.x, mTargetPitch, S_BIRD_PITCH_STEP);
    ApproachLinear(mPrevAngle.y, mTargetYaw, S_BIRD_YAW_STEP);

    s32 dd = (s16)(mPrevAngle.y - mTargetYaw);
    if (dd < -S_BIRD_MAX_BANK)
        dd = -S_BIRD_MAX_BANK;
    else if (dd > S_BIRD_MAX_BANK)
        dd = S_BIRD_MAX_BANK;
    mBank = (s16)dd;
    ApproachLinear(mAngle.z, mBank, S_BIRD_BANK_STEP);

    mHorzSpeed = FX_MUL(mFlySpeed, FX_CosIdx((u16)mPrevAngle.x >> 4));
    mSpeed.y = FX_MUL(mFlySpeed, FX_SinIdx((u16)mPrevAngle.x >> 4));
}

void daSBird_c::StateLaunchFlock() {
    if (mIsLeader) {
        daPly_c *player = ClosestPlayer();
        if (player != 0) {
            Vector3 copy;
            Vector3 diff;
            Vec3_Sub(&diff, &mPos, &player->mPos);
            copy.x = diff.x;
            copy.y = diff.y;
            copy.z = diff.z;
            if (Vec3_HorzLen(&copy) > FX32_CONST(2000))
                return;
            int n = param1 & S_BIRD_N_PARAM_MASK;
            if (n > 1) {
                for (int i = 0; i < n - 1; i++) {
                    daSBird_c *follower =
                        (daSBird_c *)dActor_c::Spawn(ACTOR_SBIRD, S_BIRD_FOLLOWER_PARAM, mPos, 0, mAreaId, -1);
                    if (follower)
                        follower->AttachToLeader(uniqueID);
                }
            }
            mTargetPos.x = -FX32_CONST(20);
            mTargetPos.z = S_BIRD_TARGET_Z;
        } else {
            return;
        }
        PlayBank3SoundAt(NCS_SE_SCT_BIRD_FLY, &mCamSpacePos);
    }
    mPrevAngle.x = S_BIRD_PITCH_BASE - Random() % S_BIRD_PITCH_RANGE;
    mPrevAngle.y = Random() >> 16;
    mFlySpeed = FX32_CONST(40);
    mState = SBIRD_STATE_FLY;
    mFlags &= ~MFLAG_THINK_WHILE_INVISIBLE;
}

void daSBird_c::StateWaitForPlayer() {
    if (mIsLeader) {
        daPly_c *player = ClosestPlayer();
        if (player != 0) {
            Vector3 copy;
            Vector3 diff;
            int len;
            Vec3_Sub(&diff, &mPos, &player->mPos);
            copy.x = diff.x;
            copy.y = diff.y;
            copy.z = diff.z;
            len = Vec3_HorzLen(&copy);
            if (len > FX32_CONST(2000))
                return;
        }
        PlayBank3SoundAt(NCS_SE_SCT_BIRD_FLY, &mCamSpacePos);
    } else {
        daSBird_c *leader = (daSBird_c *)dActor_c::FindWithID(mOwnerID);
        if (leader == 0) {
            MarkForDestruction();
            return;
        }
        if (leader->mState != SBIRD_STATE_FLY)
            return;
    }
    mPrevAngle.x = S_BIRD_PITCH_BASE - Random() % S_BIRD_PITCH_RANGE;
    mFlySpeed = FX32_CONST(40);
    mState = SBIRD_STATE_FLY;
    mFlags &= ~MFLAG_THINK_WHILE_INVISIBLE;
}

void daSBird_c::StateSpawnFlock() {
    if (mIsLeader) {
        int n = param1 & S_BIRD_N_PARAM_MASK;
        if (n > 1) {
            Vector3_16 rot = mPrevAngle;
            for (int i = 0; i < n - 1; i++) {
                Vector3 pos;
                pos.x = mPos.x + (int)((Random() % S_BIRD_SCATTER_RANGE) - S_BIRD_SCATTER_OFFSET) * FX32_CONST(1);
                pos.y = mPos.y;
                pos.z = mPos.z + (int)((Random() % S_BIRD_SCATTER_RANGE) - S_BIRD_SCATTER_OFFSET) * FX32_CONST(1);
                rot.y = (short)(rot.y + (short)(Random() >> 16));
                daSBird_c *follower =
                    (daSBird_c *)dActor_c::Spawn(ACTOR_SBIRD, 0, pos, &rot, mAreaId, -1);
                if (follower)
                    follower->AttachToLeader(uniqueID);
            }
        }
        mTargetPos.x = -FX32_CONST(20);
        mTargetPos.z = S_BIRD_TARGET_Z;
    }
    mState = SBIRD_STATE_WAIT_FOR_PLAYER;
}

s32 daSBird_c::CleanupResources() {
    gBirdFlyAnimationFile.Release();
    gBirdModelFile.Release();
    return 1;
}

void daSBird_c::OnPendingDestroy() {}

s32 daSBird_c::Render() {
    mAnmModel.Render(0);
    return 1;
}

s32 daSBird_c::Behavior() {
    (this->*sSBirdStates.slots[mState])();
    Vector3 scaledPos;
    Vec3_Asr(&scaledPos, &mPos, S_BIRD_POS_SHIFT);
    MtxStack::transS(scaledPos.x, scaledPos.y, scaledPos.z);
    mAngle.y = mPrevAngle.y;
    Matrix4x3_ApplyInPlaceToRotationZ(&MtxStack::get(), mAngle.z);
    MtxStack::YrotM(mAngle.y);
    mAnmModel.mat4x3 = MtxStack::get();
    DropShadowRadHeight(mShadowModel, mAnmModel.mat4x3, FX32_CONST(30), FX32_CONST(2000), S_BIRD_SHADOW_ALPHA);
    mAnmModel.Advance();
    return 1;
}

s32 daSBird_c::InitResources() {
    BMD_File *modelFile = dExtSimpleModel_c::LoadFile(gBirdModelFile);
    mAnmModel.SetFile(modelFile, 1, 1);
    BCA_File *animFile = dExtFrameCtrl_c::LoadFile(gBirdFlyAnimationFile);
    mAnmModel.SetAnim((BCA_File *)animFile, ANIM_LOOP, FX32_ONE, 0);
    mShadowModel.InitCylinder();
    mPos.y += FX32_CONST(10);
    mVertAccel = 0;
    mTerminalVelocity = -FX32_CONST(50);
    mIsLeader = 1;
    mOwnerID = uniqueID;
    mTargetPos.x = mPos.x;
    mTargetPos.y = mPos.y;
    mTargetPos.z = mPos.z;
    mState = SBIRD_STATE_SPAWN_FLOCK;
    return 1;
}

daSBird_c *daSBird_c_classInit() {
    return new daSBird_c();
}

ModelFile gBirdModelFile(1080);
AnimFile gBirdFlyAnimationFile(1081);

SBirdStateTable sSBirdStates;
