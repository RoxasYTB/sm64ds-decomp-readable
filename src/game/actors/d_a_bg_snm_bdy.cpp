//cpp
/* daBgSnmBdy_c -- the rolling snowman's body (BIG_SNOWMAN_BODY 274), ov072.
 *
 * A snowball that talks, then rolls. State0 waits for the closest player
 * within 270.0 and starts a talk; State1 shows message 0xb0 and pauses 21
 * frames. State2 rolls along path param1 & 0xff at up to 40.0, growing to
 * scale 1.5, kicking up dust and hurting a Mario it touches while moving.
 * At the path's end it takes State3 if the talker kept up (reached the
 * course point the sinit stores at gBgSnmBdyReachPoint, IsPlayerNearCenter);
 * otherwise State4 rolls on until it falls below Y 0xfe363c80. State3 turns
 * toward the landing point at gBgSnmBdyLandingPoint, and within 380.0 flags
 * BIG_SNOWMAN_HEAD (0x111, mBodyArriving = 1), jumps, and on landing sets off an
 * Earthquake and snaps onto that point. State5 waits until its home is well
 * away from the camera, then respawns there in State0.
 *
 * ov072 is BABY_PENGUIN / BIG_SNOWMAN / SNOWMAN_HEAD / SNOWMAN_BODY. RTTI
 * names this class; the class run is daBgSnmBdy_c..daBgSnmBdy_c_classInit
 * (28 functions), and the factory at daBgSnmBdy_c_classInit allocates exactly
 * sizeof(daBgSnmBdy_c) and ends at the next class's D1.
 *
 * Source is highest-ROM-address first: mwccarm emits ordinary sections in
 * reverse, so the factory leads and the inline destructor, declared last on
 * the class, emits the retail D1/D0 pair at the bottom with no D2. The
 * class-local operator new routes `new daBgSnmBdy_c()` at fBase_c's
 * allocator, so the compiler owns the vptr store.
 *
 * deslop leftovers:
 * - daPly_c::Hurt (HurtPlayer): not declared on daPly_c.h.
 * - dBgCh_Actr_UpdateContinuous_Veneer (UpdateGroundCollision): retail
 *   bl goes to the arm9 veneer, not to UpdateContinuous itself.
 * - GetFloorResult returns an existing polygon through void *. The local
 *   cast names that borrowed dBgPi and accesses its real surface member.
 * - dBgCh_Actr::SetRadius / SetHeight (InitState0, State2) are out of
 *   line. Direct stores to mRadius / mHeight on State2 are 0x1a8 -> 0x1a0
 *   (2 words) and drop those bls.
 * - PlayBank3SoundAt (State3): Sound::Play(NCS_SEQARC_SCENE, id, pos).
 *   Sound::PlayBank3 is the twin, a different function.
 * - gBgSnmBdyModelFile, gBgSnmBdyStates, gBgSnmBdyReachPoint and
 *   gBgSnmBdyLandingPoint are descriptive names. Defining them here makes
 *   mwcc emit the retail initializer itself.
 * - Vec3_Dist, Vec3_HorzDist and Vec3_HorzAngle are declared here on
 *   const void *, so their calls take the address of the X field.
 *
 * The 0/1 values the ROM materializes in HurtPlayer and State5 come from
 * int-returning inline predicates, IsPlayerActor and IsOffScreen.
 * IsPlayerNearCenter's sign-extend/negate/re-extend is the AbsAngle inline.
 */

#include "common.h"
#include "sound_data.h"
#include "daBgSnmBdy_c.h"
#include "SpawnInfo.h"
#include "daBgSnmHed_c.h"
#include "SharedFilePtr.h"
#include "dBgCh_Gnd.h"
#include "daPly_c.h"
#include "dBgPi.h"
#include "Sound.h"
#include "Particle__System.h"
#include "dClipper.h"
#include "math/Approach.h"
#include "math/MtxStack.h"
#include "nitro/fx/fx_cp.h"
#include "math/CalcLib.h"
#include "player_talk_ids.h"

/* dActor_c::mFlags bits, after the bit table in include/dActor_c.h. */
#define MFLAG_CLIP_BEHAVIOR 0x1
#define MFLAG_OFF_SCREEN 0x8


/* Actor ids, from symbols/actor_debug_names.tsv. */
#define ACTOR_PLAYER 191
#define ACTOR_BIG_SNOWMAN_HEAD 273

#define SNM_BDY_UNUSED_TIMER_START 0x5a
#define SNM_BDY_PARAM_MASK 0xff /* param1's low byte: the path id */
#define SNM_BDY_TALK_WAIT 21
#define SNM_BDY_MSG_TALK 0xb0 /* ShowMessage id */
#define SNM_BDY_GROW_STEP 0x11
#define SNM_BDY_TURN_SHIFT 2 /* UpdateAngle's divisor argument */
#define SNM_BDY_POS_SHIFT 3
#define SNM_BDY_SHADOW_ALPHA 0xf

/* Real C++ names. Declared here, not via decl_common.h: that header's
 * other spellings of these symbols collide with this TU. */

extern "C" {

/* arm9 statics this TU reads but does not own. */
extern dClipper gClipper;
extern Matrix4x3 gViewMtx;
}

/* Runtime asset handle, distinct from the NitroFS file ID. */
enum BgSnmBdyAssetId { ASSET_BIG_SNOWMAN_BODY_BMD = 0x02ad };

/* This TU's statics, in the order the retail initializer builds them. */
ModelFile gBgSnmBdyModelFile(ASSET_BIG_SNOWMAN_BODY_BMD);

/* daBgSnmBdy_c::mStateValue, the index into gBgSnmBdyStates: the body talks,
 * rolls down its path, jumps onto the head when the player led it there, else
 * rolls off the mountain and comes back home. */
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

/* The course point the talker must reach (State2), and the landing point
 * State3 turns toward and snaps onto (IsPlayerNearCenter measures from it). */
Vector3 gBgSnmBdyReachPoint(-0xad0000, 0x290000, -0x9d0000);
Vector3 gBgSnmBdyLandingPoint(-0x1004000, -0x591000, 0x6fe000);

/* The NitroSDK fixed-point products, written as local inlines the way
 * d_s_mg_base.cpp and d_s_mg_pachinko.cpp spell FX_Mul. FX_Mul is a 20.12
 * product rounded at bit 11; FX_Mul32x64c multiplies by a 32.32 constant
 * and rounds at bit 31. */
static inline int FX_Mul(int v1, int v2) {
    return (int)(((s64)v1 * v2 + 0x800) >> 12);  /* + 0x800: half of 1 << 12, rounds to nearest */
}

static inline int FX_Mul32x64c(int v32, s64 v64c) {
    return (int)(((s64)v32 * v64c + 0x80000000LL) >> 32);  /* + 0x80000000: half of 1 << 32, rounds to nearest */
}

/* pi as a 32.32 constant: 0x3.243f6a89. */
#define FX64C_PI 0x00000003243F6A89LL

/* One full turn of a 16-bit angle, as a 20.12 multiplier. */
#define ANGLE_FULL_TURN 0xffff

/* dActor_c::mFlags bit 0x08 is written by the framework while the actor is
 * off screen. Actor ID 0xbf is PLAYER. These int-returning predicates are
 * what make the ROM materialize 0/1 before testing it. */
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

/* Reconstructed source-style names. SM64DS preserves this class's RTTI, the
 * BIG_SNOWMAN_BODY registry ID, the descriptor relationship and the factory's
 * behavior; it preserves neither identifier below. */
daBgSnmBdy_c *daBgSnmBdy_c_classInit() {
    return new daBgSnmBdy_c();
}

/* The actor profile, in SpawnInfo's layout: fBase_c reads the halfwords at
 * +4/+6 as behavior/render priorities, and dActor_c reads the actor flags at
 * +8 and passes the words at +0xc/+0x10/+0x14/+0x18 to SetRanges as clip
 * offset Y, clip radius, clip distance and far distance. SpawnInfo's field
 * names follow those consumers; the retail values are unchanged. */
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

/* dCc_c comes from the real dCcAc_c chain now that the header types
   mCylinder; Clear and Update are non-virtual there, so the direct bl is
   unchanged. */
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

/* Vtable slot 12. The ROM body is empty: the override exists only to occupy
 * the slot. */
void daBgSnmBdy_c::OnPendingDestroy()
{
}

/* Vtable slot 3. Releases the one shared file the class holds; it never
 * touches `this`. */
int daBgSnmBdy_c::CleanupResources()
{
    gBgSnmBdyModelFile.Release();
    return 1;
}

/* SetState and its int parameter are inferred spellings. The ROM proves
 * the table indexing, not the original identifier or int-versus-enum type. */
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
    case 2: /* after the message: counts down mStateTimer */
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
                (daBgSnmHed_c *)dActor_c::FindWithActorID(ACTOR_BIG_SNOWMAN_HEAD, 0); /* BIG_SNOWMAN_HEAD */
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
    case 2: /* and any other substate */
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

// The P10dBgCh_Actr in that spelling asserts a POINTER parameter. The bytes
// cannot distinguish a pointer from a reference here -- R10dBgCh_Actr would have
// matched equally well -- so the parameter type is a disclosed guess.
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
        static_cast<daPly_c *>(actor)->Hurt(pos, 2, FX32_CONST(12), 1, 0, 1); /* second argument: hurt strength, above 1 plays the damage voice */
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
