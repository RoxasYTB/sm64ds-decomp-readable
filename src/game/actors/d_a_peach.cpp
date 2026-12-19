//cpp
/* Princess Peach in the castle courtyard (PEACH_PRINCESS). Five state
 * pairs. SetState selects one, and each state writes 0..4 into mStateValue.
 * defer_codegen off: D1 then D0, no D2. Source follows the ROM.
 */
// NOTES:
// - Vec3_VertAngle and AngleDiff have no header declaration, so they stay
//   local.
#include "common.h"
#include "nitro/fx/fx.h"
#include "daPeach_c.h"
#include "dActor_c.h"
#include "daPly_c.h"
#include "SharedFilePtr.h"
#include "dExtFrameCtrl_c.h"
#include "dCc_c.h"
#include "types.h"
#include "dBgCh_Actr.h"
#include "math/Approach.h"
#include "math/CalcLib.h"
#include "math/MtxStack.h"
#include "SpawnInfo.h"
#include "nitro/fx/fx_cp.h"
#include "player_talk_ids.h"

/* Loop bounds: the number of entries each loop walks, named after the array it indexes. */
#define PEACH_NUM_ANIMATION_FILES 7

/* Message ids handed to ShowMessage, named after the function that shows each. */
#define PEACH_MSG_STATE3 0xd0

/* Opacity (0..31) of the drop shadow. */
#define PEACH_SHADOW_ALPHA 15
#define PEACH_LOOK_HORZ_STEP 0x250 /* per-frame step of mLookHorzAngle toward the player (about 3.3 degrees) */
#define PEACH_TURN_TO_PLAYER_STEP 0x514 /* per-frame turn of her body toward the player while the talk starts (about 7.1 degrees) */
#define PEACH_HEAD_BONE 18 /* the transform that mLookHorzAngle / mLookVertAngle rotate */
/* mStateValue records the pose the state set: */
#define PEACH_POSE_TALKING 1 /* waiting anim, frozen while the dialogue runs (Behavior stops Advance) */
#define PEACH_POSE_WALKING 2
#define PEACH_POSE_RUNNING 3
#define PEACH_POSE_JUMPING 4
#define PEACH_TALK_STEP_WAIT_END 2 /* talk step: wait for the player's talk to finish */

/* Actor ids, from symbols/actor_debug_names.tsv. */
#define ACTOR_PLAYER 191

struct BMD_File;
struct Vector3_16;

/* local extern: no header declares these two. */
extern "C" {
int AngleDiff(int, int);
}

/* ov085 statics. This file does not include decl_common.h.
 * sPeachAnimationFiles is the seven animation files, defined below. */

/* Runtime asset handles, distinct from the NitroFS file IDs. */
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

/* This TU's file handles, in the order the retail initializer
   builds them. */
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

/* SetState indexes this by state. Each record is {init, behavior} as SetState
   and Behavior call it; the member names predate this table and do not
   follow the record order. */
daPeach_c::StateEntry sPeachStates[5] = {
    {&daPeach_c::State4, &daPeach_c::InitState3}, {&daPeach_c::InitState1, &daPeach_c::State3},
    {&daPeach_c::State1, &daPeach_c::InitState4}, {&daPeach_c::InitState2, &daPeach_c::State2},
    {&daPeach_c::State0, &daPeach_c::InitState0},
};

#pragma defer_codegen off

/* There is nothing to write. The vptr store and the four member destructor
 * calls -- dBgCh_Actr at 0x194, dCcAc_c at 0x160, dExtShadowModel_c at 0x138,
 * dExtAnmModel_c at 0xd4 -- and then dActor_c's own step are every one a
 * consequence of `struct daPeach_c : dActor_c` and the members that
 * declaration types. D0's deallocation is the inline operator delete reached
 * through fBase_c, which is why nothing here mentions a heap.
 *
 * daPeach_c declares its destructor in the class body. The two functions
 * below demand D1 and D0, in that order: a destructor call, then a
 * delete-expression. Nothing calls either one, so the link drops them.
 * include/daPeach_c.h stays as it is. */
void PeachDemandCompleteDtor(daPeach_c *peach) {
    peach->~daPeach_c();
}

void PeachDemandDeletingDtor(daPeach_c *peach) {
    delete peach;
}

/* Peach turns her head toward the nearest player, but only when he is close
 * enough (0x15e000) and roughly in front of her (within 0x3000 of her
 * facing). Otherwise both target angles fall back to zero and she looks
 * straight ahead. The two ApproachLinear calls make the turn gradual. */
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

/* The floor normal becomes a pitch at +0xa8 so Peach stands square on a
 * slope. The wall branch reads its normal and drops it -- the ROM computes
 * the copy and uses nothing of it. */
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

/* Whether the actor whose id sits in mCylinder.otherOwner still exists and
 * is a player (actorID 0xbf). InitState0 and InitState4 call it and ignore
 * the answer. */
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

/* The model matrix is rebuilt from the body angle and the position, then
 * the head joint's own matrix (bone 18 of the animated model) is rotated by
 * the two look angles through the scratch matrix at gScratchMtx. */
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

/* The conversation, in three steps held in mTalkState: start the talk, turn
 * to face the player and put the message up, then wait for the player's talk
 * state to go back to -1. */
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

/* The same liveness question IsTouchingPlayer asks, written out here
 * instead of called -- the ROM inlines it at this one site. */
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

/* One direct release, then a LOOP over a seven-entry table of pointers.
 * Unlike every sibling in this overlay, which writes its releases out one per
 * line, Peach's animation files are reached through sPeachAnimationFiles and
 * freed by index. Seven is the count the ROM's `blt` tests against. */
int daPeach_c::CleanupResources() {
    gPeachModelFile.Release();
    s32 i = 0;
    do {
        sPeachAnimationFiles[i]->Release();
        i++;
    } while (i < PEACH_NUM_ANIMATION_FILES);
    return 1;
}

/* Empty -- the ROM body is a single `bx lr`. The override exists to suppress
 * whatever the base does on pending destroy, not to do anything itself. */
void daPeach_c::OnPendingDestroy() {}

/* Qualified dExtSimpleModel_c::Render. dExtAnmModel_c overrides the slot. */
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

/* dBgCh_Actr::Init's last parameter is a Vector3_16* as well -- the S5_ in
 * ...P10Vector3_16S5_ back-references the pointer type, it is not an int. */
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

/* PEACH_PRINCESS factory. */
daPeach_c *daPeach_c_classInit(void) {
    return new daPeach_c();
}

/* The actor profile, in SpawnInfo's layout (include/SpawnInfo.h). The
 * retail values are unchanged. */
SpawnInfo<daPeach_c> g_profile_PEACH_PRINCESS = {
    daPeach_c_classInit, /* classInit */
    0x00ba,              /* behaviorPriority */
    0x00ac,              /* renderPriority */
    0x00000003,          /* actorFlags */
    0x64000,             /* clipOffsetY */
    0x64000,             /* clipRadius */
    0x01000000,          /* clipDistance */
    0x01000000           /* farDistance */
};
