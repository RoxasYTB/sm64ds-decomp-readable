#include "game/game_common.h"
#include "nitro/fx/fx_types.h"
#include "game/actors/npc/princess_peach.h"
#include "game/actor/game_actor.h"
#include "game/player/player_actor.h"
#include "engine/file/shared_file_ref.h"
#include "engine/animation/frame_control.h"
#include "engine/collision/hitbox.h"
#include "base_types.h"
#include "engine/collision/terrain_query_actor.h"
#include "engine/math/approach_helpers.h"
#include "engine/math/calc.h"
#include "engine/math/matrix_stack.h"
#include "game/actor/spawn_params.h"
#include "nitro/fx/fx_coprocessor.h"
#include "game/player/player_dialog_ids.h"

#define PEACH_NUM_ANIMATION_FILES 7

#define PEACH_MSG_STATE3 0xd0

#define PEACH_SHADOW_ALPHA 15
#define PEACH_LOOK_HORZ_STEP 0x250
#define PEACH_TURN_TO_PLAYER_STEP 0x514
#define PEACH_HEAD_BONE 18
#define PEACH_POSE_TALKING 1
#define PEACH_POSE_WALKING 2
#define PEACH_POSE_RUNNING 3
#define PEACH_POSE_JUMPING 4
#define PEACH_TALK_STEP_WAIT_END 2

#define ACTOR_PLAYER 191

struct BMD_File;
struct Vector3_16;

extern "C" {
int AngleDiff(int, int);
}

enum daPeach_c_AssetId {
    ASSET_PEACH_JUMP_BCA = 0x03f0,
    ASSET_PEACH_JUMP_END_BCA = 0x03f1,
    ASSET_PEACH_JUMP_LOOP_BCA = 0x03f2,
    ASSET_PEACH_LOW_BMD = 0x03f3,
    ASSET_PEACH_OP_WAIT_BCA = 0x03f4,
    ASSET_PEACH_RUN_BCA = 0x03f6,
    ASSET_PEACH_WAIT_BCA = 0x03f7,
    ASSET_PEACH_WALK_BCA = 0x03f9
};

ModelFile gPeachModelFile(ASSET_PEACH_LOW_BMD);
AnimFile gPeachWaitAnimationFile(ASSET_PEACH_WAIT_BCA);
AnimFile gPeachWalkAnimationFile(ASSET_PEACH_WALK_BCA);
AnimFile gPeachRunAnimationFile(ASSET_PEACH_RUN_BCA);
AnimFile gPeachJumpAnimationFile(ASSET_PEACH_JUMP_BCA);
AnimFile gPeachJumpEndAnimationFile(ASSET_PEACH_JUMP_END_BCA);
AnimFile gPeachJumpLoopAnimationFile(ASSET_PEACH_JUMP_LOOP_BCA);
AnimFile gPeachOpWaitAnimationFile(ASSET_PEACH_OP_WAIT_BCA);
extern SharedFilePtr *const sPeachAnimationFiles[7] = {
    &gPeachWaitAnimationFile,   &gPeachWalkAnimationFile,    &gPeachRunAnimationFile,
    &gPeachJumpAnimationFile,   &gPeachJumpEndAnimationFile, &gPeachJumpLoopAnimationFile,
    &gPeachOpWaitAnimationFile,
};

daPeach_c::StateEntry sPeachStates[5] = {
    {&daPeach_c::State4, &daPeach_c::InitState3}, {&daPeach_c::InitState1, &daPeach_c::State3},
    {&daPeach_c::State1, &daPeach_c::InitState4}, {&daPeach_c::InitState2, &daPeach_c::State2},
    {&daPeach_c::State0, &daPeach_c::InitState0},
};

#pragma defer_codegen off

void PeachDemandCompleteDtor(daPeach_c *peach) {
    peach->~daPeach_c();
}

void PeachDemandDeletingDtor(daPeach_c *peach) {
    delete peach;
}

void daPeach_c::UpdateLookAt() {
    daPly_c *player = ClosestPlayer();
    if (player == 0)
        return;
    Vector3 target;
    Vector3 *playerPos = &player->mPos;
    target = *playerPos;
    int dist = Vec3_HorzDist(&mPos, &target);
    target.y = target.y - FX32_CONST(30);
    short yaw = Vec3_HorzAngle(&mPos, &target);
    short pitch = Vec3_VertAngle(&mPos, &target);
    if (dist < FX32_CONST(350.0) && AngleDiff(yaw, mAngle.y) < DEG(67.5)) {
        mTargetLookVertAngle = pitch;
        mTargetLookHorzAngle = mAngle.y - yaw;
    } else {
        mTargetLookVertAngle = 0;
        mTargetLookHorzAngle = 0;
    }
    ApproachLinear(mLookHorzAngle, mTargetLookHorzAngle, PEACH_LOOK_HORZ_STEP);
    ApproachLinear(mLookVertAngle, mTargetLookVertAngle, DEG(1.40625));
}

void daPeach_c::UpdateGroundCollision(dBgCh_Actr *clsn) {
    Vector3 floorN;
    Vector3 wallN;
    dBgCh_Actr_UpdateContinuous_Veneer(clsn);
    if (clsn->IsOnGround()) {
        clsn->GetFloorResult()->surface.CopyNormalTo(floorN);
        if (floorN.y != 0) {
            int x = FX_MUL(floorN.x, mSpeed.x);
            int z = FX_MUL(floorN.z, mSpeed.z);
            mSpeed.y = -(FX_Div(x + z, floorN.y) + FX32_CONST(8));
        }
    }
    if (clsn->IsOnWall()) {
        clsn->GetWallResult()->surface.CopyNormalTo(wallN);
    }
}

int daPeach_c::IsTouchingPlayer() {
    unsigned int id = mCylinder.otherOwner;
    void *actor;
    unsigned short kind;
    int alive;
    if (id == 0)
        return id;
    actor = dActor_c::FindWithID(id);
    if (actor == 0)
        return (int)actor;
    kind = ((dActor_c *)actor)->actorID;
    if (kind == ACTOR_PLAYER)
        alive = 1;
    else
        alive = 0;
    switch (alive) {
    case 0:
        return alive;
    default:
        return alive;
    }
}

void daPeach_c::UpdateModel() {
    Matrix4x3_FromRotationY(&mAnmModel.mat4x3, mAngle.y);
    mAnmModel.mat4x3.t.x = mPos.x >> 3;
    mAnmModel.mat4x3.t.y = mPos.y >> 3;
    mAnmModel.mat4x3.t.z = mPos.z >> 3;
    gScratchMtx = mAnmModel.data.transforms[PEACH_HEAD_BONE];
    Matrix4x3_ApplyInPlaceToRotationY(&gScratchMtx, mLookHorzAngle);
    Matrix4x3_ApplyInPlaceToRotationZ(&gScratchMtx, mLookVertAngle);
    mAnmModel.data.transforms[PEACH_HEAD_BONE] = gScratchMtx;
    DropShadowRadHeight(mShadowModel, mAnmModel.mat4x3, FX32_CONST(140), FX32_CONST(50), PEACH_SHADOW_ALPHA);
}

int daPeach_c::InitState0() {
    UpdatePos(&mCylinder);
    UpdateGroundCollision(&mWithMeshClsn);
    IsTouchingPlayer();
    return 1;
}

int daPeach_c::State0() {
    mAnmModel.SetAnim((BCA_File *)gPeachJumpAnimationFile.filePtr, ANIM_LOOP, FX32_ONE, 0);
    mAnmModel.SetFlags(ANIM_PLAY_ONCE);
    mHorzSpeed = FX32_CONST(4);
    mSpeed.y = FX32_CONST(10);
    mStateValue = PEACH_POSE_JUMPING;
    return 1;
}

int daPeach_c::State2() {
    return 1;
}

int daPeach_c::InitState2() {
    mAnmModel.SetAnim((BCA_File *)gPeachRunAnimationFile.filePtr, ANIM_LOOP, FX32_ONE, 0);
    mHorzSpeed = FX32_CONST(4);
    mStateValue = PEACH_POSE_RUNNING;
    return 1;
}

int daPeach_c::InitState4() {
    short angY = mAngle.y;
    mPrevAngle.y = angY;
    UpdatePos(&mCylinder);
    UpdateGroundCollision(&mWithMeshClsn);
    IsTouchingPlayer();
    return 1;
}

int daPeach_c::State1() {
    mAnmModel.SetAnim((BCA_File *)gPeachWalkAnimationFile.filePtr, ANIM_LOOP, FX32_ONE, 0);
    mHorzSpeed = FX32_CONST(1.5);
    mStateValue = PEACH_POSE_WALKING;
    return 1;
}

int daPeach_c::State3() {
    Vector3 msgPos;
    switch (mTalkState) {
    case 0:
        if (mTalkPlayer->StartTalk(*this, 1) != 0)
            mTalkState += 1;
        break;
    case 1:
        if (ApproachLinear(mAngle.y, Vec3_HorzAngle(&mPos, &mTalkPlayer->mPos), PEACH_TURN_TO_PLAYER_STEP) != 0) {
            msgPos.x = mPos.x;
            msgPos.y = mPos.y;
            msgPos.z = mPos.z;
            msgPos.y = msgPos.y + FX32_CONST(160);
            if (mTalkPlayer->ShowMessage(*this, PEACH_MSG_STATE3, &msgPos, 0, 0) != 0)
                mTalkState += 1;
        }
        break;
    case PEACH_TALK_STEP_WAIT_END:
        if (mTalkPlayer->GetTalkState() == PLAYER_TALK_NONE)
            SetState(0);
        break;
    }
    return 1;
}

int daPeach_c::InitState1() {
    mAnmModel.SetAnim((BCA_File *)gPeachWaitAnimationFile.filePtr, ANIM_LOOP, FX32_ONE, 0);
    mAnmModel.currFrame = 0;
    mAnmModel.Advance();
    mTalkState = 1;
    mStateValue = PEACH_POSE_TALKING;
    return 1;
}

static inline int IsPlayerActor(dActor_c *actor) {
    return actor->actorID == ACTOR_PLAYER;
}

int daPeach_c::InitState3() {
    if (mCylinder.hitFlags & DCC_TOUCHED) {
        dActor_c *a = dActor_c::FindWithID(mCylinder.otherOwner);
        if (a) {
            if (IsPlayerActor(a)) {
                mTalkPlayer = (daPly_c *)a;
                if (mTalkPlayer->StartTalk(*this, false)) {
                    SetState(1);
                }
            }
        }
    }
    return 1;
}

int daPeach_c::State4() {
    mAnmModel.SetAnim((BCA_File *)gPeachOpWaitAnimationFile.filePtr, ANIM_LOOP, FX32_ONE, 0);
    mStateValue = 0;
    return 1;
}

void daPeach_c::CallStateBehavior() {
    (this->*mState->behavior)();
}

void daPeach_c::CallStateInit() {
    (this->*mState->init)();
}

void daPeach_c::SetState(int state) {
    mState = &sPeachStates[state];
    CallStateInit();
}

int daPeach_c::CleanupResources() {
    gPeachModelFile.Release();
    s32 i = 0;
    do {
        sPeachAnimationFiles[i]->Release();
        i++;
    } while (i < PEACH_NUM_ANIMATION_FILES);
    return 1;
}

void daPeach_c::OnPendingDestroy() {}

int daPeach_c::Render() {
    mAnmModel.dExtSimpleModel_c::Render(0);
    return 1;
}

int daPeach_c::Behavior() {
    CallStateBehavior();
    UpdateLookAt();
    if (mStateValue != PEACH_POSE_TALKING)
        mAnmModel.Advance();
    mAnmModel.UpdateVerts();
    mCylinder.Clear();
    mCylinder.Update();
    UpdateModel();
    return 1;
}

int daPeach_c::InitResources() {
    BMD_File *f = dExtSimpleModel_c::LoadFile(gPeachModelFile);
    mAnmModel.SetFile(f, 1, -1);
    for (int i = 0; i < PEACH_NUM_ANIMATION_FILES; i++)
        dExtFrameCtrl_c::LoadFile(*sPeachAnimationFiles[i]);
    if (mShadowModel.InitCylinder() == 0)
        return 0;
    mCylinder.Init(this, FX32_CONST(144), FX32_CONST(192), DCC_TOUCH | DCC_PLAYER_INTERACT | DCC_CHAR_PROJECTILE, 0);
    mWithMeshClsn.Init(this, FX32_CONST(64), FX32_CONST(64), (Vector3_16 *)0, (Vector3_16 *)0);
    mVertAccel = -FX32_CONST(2);
    mTerminalVelocity = -FX32_CONST(60);
    mScale.x = FX32_ONE;
    mScale.y = FX32_ONE;
    mScale.z = FX32_ONE;
    SetState(0);
    UpdateModel();
    return 1;
}

daPeach_c *daPeach_c_classInit(void) {
    return new daPeach_c();
}

SpawnInfo<daPeach_c> g_profile_PEACH_PRINCESS = {
    daPeach_c_classInit,
    0x00ba,
    0x00ac,
    0x00000003,
    0x64000,
    0x64000,
    0x01000000,
    0x01000000
};
