#include "game/game_common.h"
#include "audio/sound_ids.h"
#include "game/actors/npc/big_snowman_body.h"
#include "game/actor/spawn_params.h"
#include "game/actors/npc/big_snowman_head.h"
#include "engine/file/shared_file_ref.h"
#include "engine/collision/terrain_query_ground.h"
#include "game/player/player_actor.h"
#include "engine/collision/surface_hit.h"
#include "audio/sound_player.h"
#include "engine/particle/particle_engine.h"
#include "engine/collision/view_culling.h"
#include "engine/math/approach_helpers.h"
#include "engine/math/matrix_stack.h"
#include "nitro/fx/fx_coprocessor.h"
#include "engine/math/calc.h"
#include "game/player/player_dialog_ids.h"

#define MFLAG_CLIP_BEHAVIOR 0x1
#define MFLAG_OFF_SCREEN 0x8

#define ACTOR_PLAYER 191
#define ACTOR_BIG_SNOWMAN_HEAD 273

#define SNM_BDY_UNUSED_TIMER_START 0x5a
#define SNM_BDY_PARAM_MASK 0xff
#define SNM_BDY_TALK_WAIT 21
#define SNM_BDY_MSG_TALK 0xb0
#define SNM_BDY_GROW_STEP 0x11
#define SNM_BDY_TURN_SHIFT 2
#define SNM_BDY_POS_SHIFT 3
#define SNM_BDY_SHADOW_ALPHA 0xf

extern "C" {
extern dClipper gClipper;
extern Matrix4x3 gViewMtx;
}

enum BgSnmBdyAssetId { ASSET_BIG_SNOWMAN_BODY_BMD = 0x02ad };

ModelFile gBgSnmBdyModelFile(ASSET_BIG_SNOWMAN_BODY_BMD);

#define SNM_BDY_STATE_WAIT 0
#define SNM_BDY_STATE_TALK 1
#define SNM_BDY_STATE_ROLL 2
#define SNM_BDY_STATE_JUMP_TO_HEAD 3
#define SNM_BDY_STATE_ROLL_OFF 4
#define SNM_BDY_STATE_RESPAWN 5

daBgSnmBdy_c::StateEntry gBgSnmBdyStates[6] = {
    {&daBgSnmBdy_c::InitState0, &daBgSnmBdy_c::State0},
    {&daBgSnmBdy_c::InitState1, &daBgSnmBdy_c::State1},
    {&daBgSnmBdy_c::InitState2, &daBgSnmBdy_c::State2},
    {&daBgSnmBdy_c::InitState3, &daBgSnmBdy_c::State3},
    {&daBgSnmBdy_c::InitState4, &daBgSnmBdy_c::State4},
    {&daBgSnmBdy_c::InitState5, &daBgSnmBdy_c::State5},
};

Vector3 gBgSnmBdyReachPoint(-0xad0000, 0x290000, -0x9d0000);
Vector3 gBgSnmBdyLandingPoint(-0x1004000, -0x591000, 0x6fe000);

static inline int FX_Mul(int v1, int v2) {
    return (int)(((s64)v1 * v2 + 0x800) >> 12);
}

static inline int FX_Mul32x64c(int v32, s64 v64c) {
    return (int)(((s64)v32 * v64c + 0x80000000LL) >> 32);
}

#define FX64C_PI 0x00000003243F6A89LL

#define ANGLE_FULL_TURN 0xffff

static inline int IsOffScreen(dActor_c *actor) {
    return (actor->mFlags & MFLAG_OFF_SCREEN) != 0;
}

static inline int IsPlayerActor(dActor_c *actor) {
    return actor->actorID == ACTOR_PLAYER;
}

static inline short AbsAngle(short angle) {
    if (angle < 0)
        angle = -angle;
    return angle;
}

daBgSnmBdy_c *daBgSnmBdy_c_classInit() {
    return new daBgSnmBdy_c();
}

SpawnInfo<daBgSnmBdy_c> g_profile_BIG_SNOWMAN_BODY = {
    daBgSnmBdy_c_classInit,
    0x0112,
    0x0085,
    2,
    0x82000,
    0x82000,
    0x01000000,
    0x01000000
};

int daBgSnmBdy_c::InitResources()
{
    Vector3 pos;
    BMD_File *file = dExtSimpleModel_c::LoadFile(gBgSnmBdyModelFile);
    mModel.SetFile(file, 1, 1);
    if (mShadowModel.InitCylinder() == 0)
        return 0;
    mCylinder.Init(this, FX32_CONST(130), FX32_CONST(260), DCC_CHAR_PROJECTILE | DCC_PLAYER_INTERACT, 0);
    mWithMeshClsn.Init(this, FX32_CONST(130), FX32_CONST(130), 0, 0);
    pos.x = mPos.x;
    pos.y = mPos.y;
    pos.z = mPos.z;
    pos.y += FX32_CONST(20);
    dBgCh_Gnd ground;
    ground.SetObjAndPos(pos, 0);
    if (ground.DetectClsn())
        mPos.y = ground.clsnY;
    else
        mPos.y = pos.y;
    mHomePos.x = mPos.x;
    mHomePos.y = mPos.y;
    mHomePos.z = mPos.z;
    mHomeAngleX = mAngle.x;
    mHomeAngleY = mAngle.y;
    mHomeAngleZ = mAngle.z;
    mUnusedTimer = SNM_BDY_UNUSED_TIMER_START;
    SetState(SNM_BDY_STATE_WAIT);
    mTalkPlayer = 0;
    mShadowMat = IDENTITY_MATRIX4X3;
    UpdateModel();
    mPath.FromID(param1 & SNM_BDY_PARAM_MASK);
    return 1;
}

int daBgSnmBdy_c::Behavior()
{
    CallStateBehavior();
    mCylinder.Clear();
    mCylinder.Update();
    UpdateModel();
    return 1;
}

int daBgSnmBdy_c::Render()
{
    mModel.Render(&mScale);
    return 1;
}

void daBgSnmBdy_c::OnPendingDestroy()
{
}

int daBgSnmBdy_c::CleanupResources()
{
    gBgSnmBdyModelFile.Release();
    return 1;
}

void daBgSnmBdy_c::SetState(int state)
{
    mState = &gBgSnmBdyStates[state];
    CallStateInit();
}

void daBgSnmBdy_c::CallStateInit()
{
    (this->*mState->init)();
}

void daBgSnmBdy_c::CallStateBehavior()
{
    (this->*mState->behavior)();
}

int daBgSnmBdy_c::InitState0()
{
    mVertAccel = 0;
    mTerminalVelocity = 0;
    mScale.x = FX32_CONST(0.5);
    mScale.y = FX32_CONST(0.5);
    mScale.z = FX32_CONST(0.5);
    mRadius = FX_Mul(mScale.x, FX32_CONST(130));
    mCylinder.radius = mRadius;
    mCylinder.height = mRadius << 1;
    mWithMeshClsn.SetRadius(mRadius);
    mWithMeshClsn.SetHeight(mRadius);
    SetRanges(mRadius, mRadius, FX32_CONST(4096), FX32_CONST(4096));
    mFlags |= MFLAG_CLIP_BEHAVIOR;
    mStateValue = SNM_BDY_STATE_WAIT;
    return 1;
}

int daBgSnmBdy_c::State0()
{
    daPly_c *player = ClosestPlayer();
    if (Vec3_HorzDist(&mPos, &player->mPos) < FX32_CONST(270)) {
        if (player->StartTalk(*this, 1)) {
            mTalkPlayer = player;
            SetState(SNM_BDY_STATE_TALK);
        }
    }
    return 1;
}

int daBgSnmBdy_c::InitState1()
{
    mSubstate = 0;
    mStateTimer = SNM_BDY_TALK_WAIT;
    mStateValue = SNM_BDY_STATE_TALK;
    return 1;
}

int daBgSnmBdy_c::State1()
{
    Vector3 messagePos;
    messagePos.x = mPos.x;
    messagePos.y = mPos.y;
    messagePos.z = mPos.z;
    messagePos.y += FX32_CONST(150);
    switch (mSubstate) {
    case 0:
        if (mTalkPlayer->ShowMessage(*this, SNM_BDY_MSG_TALK, &messagePos, 0, 0) == 0)
            break;
        mSubstate++;
        break;
    case 1:
        if (mTalkPlayer->GetTalkState() != PLAYER_TALK_NONE)
            break;
        mSubstate++;
        break;
    case 2:
        if (DecIfAbove0_Short(&mStateTimer) == 0)
            SetState(SNM_BDY_STATE_ROLL);
        break;
    }
    return 1;
}

int daBgSnmBdy_c::InitState2()
{
    mVertAccel = -FX32_CONST(2);
    mTerminalVelocity = -FX32_CONST(60);
    mFlags &= ~MFLAG_CLIP_BEHAVIOR;
    mPathNode = 0;
    mHorzSpeed = 0;
    mStateValue = SNM_BDY_STATE_ROLL;
    return 1;
}

int daBgSnmBdy_c::State2()
{
    int growScale;
    int newScale;
    ApproachLinear(mHorzSpeed, FX32_CONST(40), FX32_CONST(0.25));
    if (DecIfAbove0_Short(&mStateTimer) == 0) {
        growScale = mScale.x;
        ApproachLinear(growScale, FX32_CONST(1.5), SNM_BDY_GROW_STEP);
        newScale = growScale;
        mScale.x = newScale;
        mScale.y = newScale;
        mScale.z = newScale;
        mRadius = FX_Mul(growScale, FX32_CONST(130));
        mCylinder.radius = mRadius;
        mCylinder.height = mRadius << 1;
        mWithMeshClsn.SetRadius(mRadius);
        mWithMeshClsn.SetHeight(mRadius);
        SetRanges(mRadius, mRadius, FX32_CONST(4096), FX32_CONST(4096));
    }
    if (AdvancePath() != 0) {
        if (mPlayerReachedPath != 0 && IsPlayerNearCenter() != 0)
            SetState(SNM_BDY_STATE_JUMP_TO_HEAD);
        else
            SetState(SNM_BDY_STATE_ROLL_OFF);
    }
    Particle::RunningSlidingDustAt(mPos.x, mPos.y, mPos.z);
    mSoundID = Sound::PlayLong(mSoundID, NCS_SEQARC_SCENE, NCS_SE_SCL_ROCKROLL, mCamSpacePos, 0);
    UpdateRollAngle();
    UpdatePos(&mCylinder);
    UpdateGroundCollision(&mWithMeshClsn);
    HurtPlayer();
    if (mPlayerReachedPath == 0) {
        if (Vec3_Dist(&gBgSnmBdyReachPoint, &mTalkPlayer->mPos) < FX32_CONST(768))
            mPlayerReachedPath = 1;
    }
    return 1;
}

int daBgSnmBdy_c::InitState3()
{
    mSubstate = 0;
    mStateValue = SNM_BDY_STATE_JUMP_TO_HEAD;
    return 1;
}

int daBgSnmBdy_c::State3() {
    switch (mSubstate) {
    case 0: {
        int distToLanding = Vec3_HorzDist(&gBgSnmBdyLandingPoint, &mPos);
        UpdateAngle(mAngle.y, Vec3_HorzAngle(&mPos, &gBgSnmBdyLandingPoint), SNM_BDY_TURN_SHIFT, DEG(8.4375));
        mPrevAngle.y = mAngle.y;
        Particle::RunningSlidingDustAt(mPos.x, mPos.y, mPos.z);
        mSoundID = Sound::PlayLong(mSoundID, NCS_SEQARC_SCENE, NCS_SE_SCL_ROCKROLL, mCamSpacePos, 0);
        if (distToLanding < FX32_CONST(380)) {
            daBgSnmHed_c *head =
                (daBgSnmHed_c *)dActor_c::FindWithActorID(ACTOR_BIG_SNOWMAN_HEAD, 0);
            head->mBodyArriving = 1;
            PlayBank3SoundAt(NCS_SE_SCT_GYK_JUMP, &mCamSpacePos);
            mSpeed.y = FX32_CONST(29);
            mHorzSpeed = FX32_CONST(14);
            mSubstate++;
        }
    } break;
    case 1:
        if (mWithMeshClsn.JustHitGround() != 0) {
            Vector3 landPos;
            landPos.x = mPos.x;
            landPos.y = mPos.y;
            landPos.z = mPos.z;
            Earthquake(landPos, FX32_CONST(1500));
            mPos.x = gBgSnmBdyLandingPoint.x;
            mPos.y = gBgSnmBdyLandingPoint.y;
            mPos.z = gBgSnmBdyLandingPoint.z;
            mAngle.x = 0;
            mAngle.y = DEG(-90);
            mHorzSpeed = 0;
            mSubstate++;
        }
        break;
    case 2:
    default:
        break;
    }

    UpdateRollAngle();
    UpdatePos(&mCylinder);
    UpdateGroundCollision(&mWithMeshClsn);
    HurtPlayer();
    return 1;
}

int daBgSnmBdy_c::InitState4()
{
    mFlags &= ~MFLAG_CLIP_BEHAVIOR;
    mStateValue = SNM_BDY_STATE_ROLL_OFF;
    return 1;
}

int daBgSnmBdy_c::State4()
{
    ApproachLinear(mHorzSpeed, FX32_CONST(40), FX32_CONST(0.25));
    Particle::RunningSlidingDustAt(mPos.x, mPos.y, mPos.z);
    mSoundID = Sound::PlayLong(mSoundID, NCS_SEQARC_SCENE, NCS_SE_SCL_ROCKROLL, mCamSpacePos, 0);
    UpdateRollAngle();
    UpdatePos(&mCylinder);
    UpdateGroundCollision(&mWithMeshClsn);
    HurtPlayer();
    if (mPos.y < -FX32_CONST(7324.21875))
        SetState(SNM_BDY_STATE_RESPAWN);
    return 1;
}

int daBgSnmBdy_c::InitState5()
{
    mFlags &= ~MFLAG_CLIP_BEHAVIOR;
    mStateValue = SNM_BDY_STATE_RESPAWN;
    return 1;
}

int daBgSnmBdy_c::State5()
{
    if (!IsOffScreen(this))
        return 1;
    Vector3 clipResult;
    Vector3 homePos;
    Vec3_Asr(&homePos, &mHomePos, SNM_BDY_POS_SHIFT);
    if (gClipper.TransformAndClip(gViewMtx, homePos, FX32_CONST(31.25), clipResult) < FX32_CONST(4500))
        return 1;
    mPos.x = mHomePos.x;
    mPos.y = mHomePos.y;
    mPos.z = mHomePos.z;
    mAngle.x = mHomeAngleX;
    mAngle.y = mHomeAngleY;
    mAngle.z = mHomeAngleZ;
    mPrevAngle.x = mAngle.x;
    mPrevAngle.y = mAngle.y;
    mPrevAngle.z = mAngle.z;
    mTalkPlayer = 0;
    SetState(SNM_BDY_STATE_WAIT);
    return 1;
}

void daBgSnmBdy_c::UpdateModel()
{
    Matrix4x3_FromRotationXYZExt(&mModel.mat4x3, mAngle.x, mAngle.y, mAngle.z);
    mModel.mat4x3.t.x = mPos.x >> 3;
    mModel.mat4x3.t.y = (mPos.y + mRadius) >> 3;
    mModel.mat4x3.t.z = mPos.z >> 3;
    mShadowMat.t.x = mPos.x >> 3;
    mShadowMat.t.y = (mPos.y + mRadius) >> 3;
    mShadowMat.t.z = mPos.z >> 3;
    DropShadowRadHeight(mShadowModel, mShadowMat, mRadius << 1, mRadius << 1, SNM_BDY_SHADOW_ALPHA);
}

void daBgSnmBdy_c::UpdateGroundCollision(dBgCh_Actr *mc)
{
    Vector3 normal;
    dBgPi *floorResult;
    dBgCh_Actr_UpdateContinuous_Veneer(mc);
    if (mc->IsOnGround() == 0) return;
    floorResult = mc->GetFloorResult();
    floorResult->surface.CopyNormalTo(normal);
    if (normal.y == 0) return;
    {
        int alongX = FX_Mul(normal.x, mSpeed.x);
        int alongZ = FX_Mul(normal.z, mSpeed.z);
        mSpeed.y = -(FX_Div(alongX + alongZ, normal.y) + FX32_CONST(8));
    }
}

int daBgSnmBdy_c::HurtPlayer()
{
    dActor_c *actor;
    u32 id;
    Vector3 pos;

    id = mCylinder.otherOwner;
    if (id == 0) return 0;
    actor = dActor_c::FindWithID(id);
    if (actor == 0 || !IsPlayerActor(actor))
        return 0;
    if (mHorzSpeed != 0) {
        pos.x = mPos.x;
        pos.y = mPos.y;
        pos.z = mPos.z;
        static_cast<daPly_c *>(actor)->Hurt(pos, 2, FX32_CONST(12), 1, 0, 1);
    }
    return 1;
}

int daBgSnmBdy_c::AdvancePath()
{
    Vector3 node;
    int numNodes;
    mPath.GetNode(node, mPathNode);
    int dist = Vec3_HorzDist(&mPos, &node);
    UpdateAngle(mAngle.y, Vec3_HorzAngle(&mPos, &node), SNM_BDY_TURN_SHIFT, DEG(8.4375));
    mPrevAngle.y = mAngle.y;
    if (dist < mRadius) {
        numNodes = mPath.NumNodes();
        mPathNode = mPathNode + 1;
        if (mPathNode >= numNodes - 1)
            return 1;
    }
    return 0;
}

void daBgSnmBdy_c::UpdateRollAngle()
{
    int circumference = FX_Mul32x64c(mRadius << 1, FX64C_PI);
    fx32 turns = FX_Div(mHorzSpeed, circumference);
    mAngle.x = (short)(mAngle.x + FX_Mul(turns, ANGLE_FULL_TURN));
}

int daBgSnmBdy_c::IsPlayerNearCenter()
{
    int bodyDist = Vec3_Dist(&gBgSnmBdyLandingPoint, &mPos);
    int playerDist = Vec3_Dist(&gBgSnmBdyLandingPoint, &mTalkPlayer->mPos);
    int bodyAngle = Vec3_HorzAngle(&gBgSnmBdyLandingPoint, &mPos);
    int playerAngle = Vec3_HorzAngle(&gBgSnmBdyLandingPoint, &mTalkPlayer->mPos);
    int angleDiff = bodyAngle - playerAngle;
    if ((playerDist < bodyDist && AbsAngle((short)angleDiff) < DEG(9.84375)) ||
        Vec3_Dist(&gBgSnmBdyLandingPoint, &mTalkPlayer->mPos) < FX32_CONST(768))
        return 1;
    return 0;
}
