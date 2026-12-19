//cpp
/* *
 * d_a_holhei.cpp
 * Object - Chuckya (HOLHEI 190)
 *
 * ov062/daHolhei_c. Source order is the reverse of the ROM: mwccarm emits
 * one .text section per function backwards. The destructor stays inline in
 * include/daHolhei_c.h so the cartridge gets D1 then D0 and no D2.
 *
 * The file handles, the carry offsets, the ten state records and
 * g_profile_HOLHEI are this TU's statics; mwcc emits their initializer,
 * __sinit_d_a_holhei.cpp. Each file handle's filePtr is the
 * loaded BMD or BCA. The records keep their data_ov062_* address names;
 * their two handlers are now named for the state they run.
 *
 * Known limits, measured in this TU:
 * - UpdateHeldShadow reloads mHeld before each pos word.
 *   St_Walk_Main copies the player's position through one int pointer;
 *   three separate pl->mPos loads change the code.
 * - BuildHoldMatrix hands &mHoldMtx out through this object's
 *   mCarryMatrix; a grabbed actor's mCarryMatrix gates the hold path.
 *
 * Naming: ChangeState is coined, and so is every St_<State>_Init /
 * St_<State>_Main pair -- the suffix names the record slot the handler
 * sits in, as in daEykn_c and daPly_c. The state handlers and ChangeState
 * are members.
 */

#include "common.h"
#include "daHolhei_c.h"
#include "SharedFilePtr.h"
#include "daPly_c.h"
#include "dCamera_c.h"
#include "SurfaceInfo.h"
#include "dBgPi.h"
#include "Sound.h"
#include "math/Approach.h"
#include "math/CalcLib.h"
#include "SpawnInfo.h"
#include "LevelRng.h"
#include "math/MtxStack.h"
#include "sound_data.h"
#include "Sublevel.h"


/* Actor ids, from symbols/actor_debug_names.tsv. */
#define ACTOR_PLAYER 191

#define HOLHEI_EXTRA_COINS 4
#define HOLHEI_KILL_MODE 3 /* UpdateKillByInvincibleChar's last argument */
#define HOLHEI_WM_CLSN_MODE 3 /* UpdateWMClsn's second argument */
#define HOLHEI_SHADOW_ALPHA 0xf
#define HOLHEI_TURN_DIV 0xa /* ApproachAngle divisor of its turns */
#define HOLHEI_TURN_WAIT_FRAMES 60
#define HOLHEI_WALK_MIN_FRAMES 0x64 /* a walk lasts this many frames plus 0 to 63 */
#define HOLHEI_WALL_TURN_FRAMES 70
#define HOLHEI_SLOPE_TURN_FRAMES 20
#define HOLHEI_CHASE_COOLDOWN 30
#define HOLHEI_CHARGE_STEP_ATTACK 2 /* mChargeStep once it is within 60 units of the chase point */
#define HOLHEI_LIFT_MIN_FRAMES 0x14 /* a lift lasts this many frames plus 0 to 31 */
#define HOLHEI_THROW_FRAME 0x14 /* throw animation frame that releases the held actor */
#define HOLHEI_OBSTRUCTION_SLOPE 2 /* ClassifyObstruction's result for a slope too steep (1 is a wall) */
#define HOLHEI_MAX_SLOPE 0x1000 /* pitch along its heading above which a slope counts as an obstruction */

/* A state record: ChangeState stores its address in mState
   and calls a non-null enter; past the UpdateKillByInvincibleChar check,
   Behavior calls a non-null update. Every handler returns 1. */
typedef int (daHolhei_c::*HolheiStateFn)();
struct HolheiState {
    HolheiStateFn enter;  /* 0x0 */
    HolheiStateFn update; /* 0x8 */
};

extern void PlayBank3SoundAtPosition(unsigned int a, const Vector3 *p);
extern int gLevelMinY;
extern dCamera_c *gCamera;
extern "C" int ApproachAsymptoticMinStep(void *, int, int, int, int);
extern signed char gCurrentSublevel;
extern "C" int AngleDiff(int a, int b);

/* Resource handles owned by this TU. The static initializer constructs the
   model (id 0x327) and five animations (ids 0x328..0x32c) and registers each
   destructor. Names follow the runtime asset paths; they are reconstructed
   identifiers. */

/* Runtime asset handles resolved through the overlay 0 file table. */
enum HolheiAssetId {
    ASSET_HORUHEI_BMD = 0x0327,
    ASSET_HORUHEI_LIFT_BCA = 0x0328,
    ASSET_HORUHEI_LIFT_LOOP_BCA = 0x0329,
    ASSET_HORUHEI_STRUGGLE_BCA = 0x032a,
    ASSET_HORUHEI_THROW_BCA = 0x032b,
    ASSET_HORUHEI_WALK_BCA = 0x032c
};

/* This TU's statics, in the order the retail initializer
   builds them. */
ModelFile gHoruheiModelFile(ASSET_HORUHEI_BMD);
AnimFile gHoruheiLiftAnimationFile(ASSET_HORUHEI_LIFT_BCA);
AnimFile gHoruheiLiftLoopAnimationFile(ASSET_HORUHEI_LIFT_LOOP_BCA);
AnimFile gHoruheiStruggleAnimationFile(ASSET_HORUHEI_STRUGGLE_BCA);
AnimFile gHoruheiThrowAnimationFile(ASSET_HORUHEI_THROW_BCA);
AnimFile gHoruheiWalkAnimationFile(ASSET_HORUHEI_WALK_BCA);

/* Where a carried actor sits, indexed by its param1 == 2 in
   HomeCarryOffset. */
Vector3 sHolheiCarryOffsets[2] = {
    Vector3(0x2c000, -0x14000, -0x78000),
    Vector3(0x44000, -0x14000, -0x78000),
};

/* State records: {enter, update}. Each record's pair is named for the state
   it runs; the records themselves keep their address names, because nothing
   in the ROM says what this file called them. */
HolheiState sTurnHomeState = {&daHolhei_c::St_TurnHome_Init, &daHolhei_c::St_TurnHome_Main};
HolheiState sWalkState = {&daHolhei_c::St_Walk_Init, &daHolhei_c::St_Walk_Main};
HolheiState sWallTurnState = {&daHolhei_c::St_WallTurn_Init, &daHolhei_c::St_WallTurn_Main};
HolheiState sSlopeTurnState = {&daHolhei_c::St_SlopeTurn_Init, &daHolhei_c::St_SlopeTurn_Main};
HolheiState sChargeState = {&daHolhei_c::St_Charge_Init, &daHolhei_c::St_Charge_Main};
HolheiState sGrabbedState = {&daHolhei_c::St_Grabbed_Init, &daHolhei_c::St_Grabbed_Main};
HolheiState sHolheiThrownState = {&daHolhei_c::St_Thrown_Init, &daHolhei_c::St_Thrown_Main};
HolheiState sLiftState = {&daHolhei_c::St_Lift_Init, &daHolhei_c::St_Lift_Main};
HolheiState sLiftLoopState = {&daHolhei_c::St_LiftLoop_Init, &daHolhei_c::St_LiftLoop_Main};
HolheiState sThrowState = {&daHolhei_c::St_Throw_Init, &daHolhei_c::St_Throw_Main};

/* Actor ID 0xbf is PLAYER. The mFlags bits this file tests (0x100, 0x400,
   0x2000, 0x4000) are undocumented, so they go through IsFlagSet. Both are
   int-returning: that is what makes the ROM materialize the 0/1 before
   testing it. */
static inline int IsPlayerActor(dActor_c *actor) {
    return actor->actorID == ACTOR_PLAYER;
}

static inline int IsFlagSet(dActor_c *actor, u32 bit) {
    return (actor->mFlags & bit) != 0;
}

/* The cartridge's body is the one `new`: 0x438 into fBase_c::operator new,
   dEnemyBase_c's C2, this TU's vtable, then the member C1s. */
daHolhei_c *daHolhei_c_classInit(void) {
    return new daHolhei_c();
}

/* The actor profile, in SpawnInfo's layout (include/SpawnInfo.h): the
   factory, behavior and render priorities (the behavior priority equals the
   HOLHEI registry id, 190), actor flags, then the clip offset Y, clip radius,
   clip distance and far distance passed to SetRanges. The retail values are
   unchanged. */
SpawnInfo<daHolhei_c> g_profile_HOLHEI = {
    daHolhei_c_classInit, 0x00be, 0x0064, 0x10000003, 0xc8000, 0x320000, 0x01000000, 0x01000000};

s32 daHolhei_c::OnAimedAtWithEgg() {
    return FX32_CONST(202);
}

/* One model and five animations, the shadow, both collision volumes,
   home and previous positions, then the starting state. */
int daHolhei_c::InitResources()
{
    mModel.SetFile(dExtSimpleModel_c::LoadFile(gHoruheiModelFile), 1, -1);
    mShadowModel.InitCylinder();
    dExtFrameCtrl_c::LoadFile(gHoruheiLiftAnimationFile);
    dExtFrameCtrl_c::LoadFile(gHoruheiLiftLoopAnimationFile);
    dExtFrameCtrl_c::LoadFile(gHoruheiStruggleAnimationFile);
    dExtFrameCtrl_c::LoadFile(gHoruheiThrowAnimationFile);
    dExtFrameCtrl_c::LoadFile(gHoruheiWalkAnimationFile);
    mVertAccel = -FX32_CONST(3);
    mTerminalVelocity = -FX32_CONST(30);
    mdCc_c.Init(this, FX32_CONST(200), FX32_CONST(250), DCC_CHAR_PROJECTILE | DCC_ENEMY, DCC_MEGA_CHARACTER | DCC_GRAB | DCC_EGG);
    mModel.speed = FX32_ONE;
    mMeshClsn.Init(this, FX32_CONST(280), FX32_CONST(280), 0, 0);
    mHomePos.x = mPos.x;
    mHomePos.y = mPos.y;
    mHomePos.z = mPos.z;
    mCoinType = ENEMY_COIN_PLAIN;
    mExtraCoinCount = HOLHEI_EXTRA_COINS;
    mPrevPosX = mPos.x;
    mPrevPosY = mPos.y;
    mPrevPosZ = mPos.z;
    ChangeState(&sWalkState);
    return 1;
}

int daHolhei_c::Behavior()
{
    if (UpdateKillByInvincibleChar(mMeshClsn, mModel, HOLHEI_KILL_MODE))
        return 1;

    DecIfAbove0_Short(&mStateTimer);
    DecIfAbove0_Short(&mTurnWait);
    DecIfAbove0_Short(&mChaseCooldown);

    {
        HolheiState* m = mState;
        if (m->update != 0)
            (this->*(m->update))();
    }

    mAngle.x = mPrevAngle.x;
    mAngle.y = mPrevAngle.y;
    mAngle.z = mPrevAngle.z;
    UpdatePos(&mdCc_c);

    if (mState != &sGrabbedState) {
        if (mState != &sHolheiThrownState && mState != &sSlopeTurnState) {
            int atEdge = 0;
            signed char t = gCurrentSublevel;
            if (t == SUBLEVEL_HIGH_MT) {
                if (mPos.x > -FX32_CONST(1700))
                    atEdge = 1;
            } else if (t == SUBLEVEL_WATER_CITY) {
                if (mPos.z < -FX32_CONST(3340))
                    atEdge = 1;
            }
            if (atEdge != 0 ||
                (mHorzSpeed != 0 && IsGoingOffCliff(mMeshClsn, FX32_CONST(60), DEG(56.997), 0, 1, FX32_CONST(50)))) {
                mHorzSpeed = 0;
                mEdgeStop = 1;
                mPos.x = mPrevPosX;
                mPos.y = mPrevPosY;
                mPos.z = mPrevPosZ;
            } else {
                if (mEdgeStop == 1)
                    mEdgeStop = 0;
            }
        }
        mPrevPosX = mPos.x;
        mPrevPosY = mPos.y;
        mPrevPosZ = mPos.z;
        UpdateWMClsn(mMeshClsn, HOLHEI_WM_CLSN_MODE);
    }

    if (mState == &sTurnHomeState || mState == &sWalkState ||
        mState == &sChargeState || mState == &sWallTurnState) {
        HandleCylinderHit();
    }

    mdCc_c.Clear();
    mModel.Advance();
    mModel.UpdateVerts();

    dActor_c *held = mHeld;
    if (held != 0 && IsFlagSet(this, ACTOR_FLAG_CARRIED) && held->mCarryMatrix != 0) {
        UpdateHeldShadow();
    } else {
        mdCc_c.Update();
        mCarryOffs.x = 0;
        mCarryOffs.y = 0;
        mCarryOffs.z = 0;
        BuildHoldMatrix();
        UpdateShadow();
    }
    return 1;
}

int daHolhei_c::Render()
{
    dActor_c *held = mHeld;
    if (held != 0 && IsFlagSet(this, ACTOR_FLAG_CARRIED) && held->mCarryMatrix != 0)
        HomeCarryOffset();
    /* dExtAnmModel_c overrides Render; the ROM calls dExtSimpleModel_c::Render on this member. */
    mModel.dExtSimpleModel_c::Render((const Vector3 *)0);
    return 1;
}

void daHolhei_c::OnPendingDestroy()
{
}

int daHolhei_c::CleanupResources()
{
    gHoruheiModelFile.Release();
    gHoruheiLiftAnimationFile.Release();
    gHoruheiLiftLoopAnimationFile.Release();
    gHoruheiStruggleAnimationFile.Release();
    gHoruheiThrowAnimationFile.Release();
    gHoruheiWalkAnimationFile.Release();
    return 1;
}

/* Home the carry offset toward the param1-selected Vector3, then publish
   the carried matrix onto the model. */
void daHolhei_c::HomeCarryOffset() {
    int idx = 0;
    if (mHeld->param1 == PLAYER_CHAR_WARIO)
        idx = 1;
    ApproachAsymptoticMinStep(&mCarryOffs.x, sHolheiCarryOffsets[idx].x, FX32_CONST(0.5), FX32_CONST(1000), FX32_CONST(0.0010));
    ApproachAsymptoticMinStep(&mCarryOffs.y, sHolheiCarryOffsets[idx].y, FX32_CONST(0.5), FX32_CONST(1000), FX32_CONST(0.0010));
    ApproachAsymptoticMinStep(&mCarryOffs.z, sHolheiCarryOffsets[idx].z, FX32_CONST(0.5), FX32_CONST(1000), FX32_CONST(0.0010));
    Matrix4x3 *r = UpdateCarry(*mHeld, mCarryOffs);
    mModel.mat4x3 = *r;
}

/* Bone 3's transform times the model's yaw, stored where a holder looks. */
void daHolhei_c::BuildHoldMatrix() {
    Matrix4x3_FromRotationY(&mModel.mat4x3, mAngle.y);
    mModel.mat4x3.t.x = mPos.x >> 3;
    mModel.mat4x3.t.y = mPos.y >> 3;
    mModel.mat4x3.t.z = mPos.z >> 3;
    MTX_Concat43(&mModel.data.transforms[3], &mModel.mat4x3, &mHoldMtx);
    mCarryMatrix = &mHoldMtx;
}

/* Shadow under this actor. Off the ground the radius grows. */
void daHolhei_c::UpdateShadow() {
    mShadowMtx = IDENTITY_MATRIX4X3;
    mShadowMtx.t.x = mPos.x >> 3;
    mShadowMtx.t.y = mPos.y >> 3;
    mShadowMtx.t.z = mPos.z >> 3;
    if (mMeshClsn.IsOnGround() != 0) {
        DropShadowRadHeight(mShadowModel, mShadowMtx, FX32_CONST(300), FX32_CONST(50), HOLHEI_SHADOW_ALPHA);
    } else {
        DropShadowRadHeight(mShadowModel, mShadowMtx, FX32_CONST(300), FX32_CONST(1000), HOLHEI_SHADOW_ALPHA);
    }
}

/* Shadow under the held actor. mHeld is reloaded before each word. */
void daHolhei_c::UpdateHeldShadow() {
    mShadowMtx = IDENTITY_MATRIX4X3;
    mShadowMtx.t.x = mHeld->mPos.x >> 3;
    mShadowMtx.t.y = mHeld->mPos.y >> 3;
    mShadowMtx.t.z = mHeld->mPos.z >> 3;
    DropShadowRadHeight(mShadowModel, mShadowMtx, FX32_CONST(300), FX32_CONST(50), HOLHEI_SHADOW_ALPHA);
}

/* Coined name. Switches to state p and runs its enter function, if any;
   Behavior runs the record's update from then on. */
int daHolhei_c::ChangeState(HolheiState *p) {
    mState = p;
    HolheiState *q = mState;
    if (q->enter == 0)
        return 1;
    return (this->*q->enter)();
}

/* Face home, on the walk animation, and wait before turning. */
int daHolhei_c::St_TurnHome_Init() {
    mTurnWait = HOLHEI_TURN_WAIT_FRAMES;
    mChargeStep = 0;
    mModel.speed = FX32_ONE;
    mModel.SetAnim((BCA_File *)(gHoruheiWalkAnimationFile.filePtr), ANIM_LOOP, FX32_ONE, 0);
    mTargetAngY = Vec3_HorzAngle(&mPos, &mHomePos);
    return 1;
}

/* Brake, then turn onto mTargetAngY and go back to the walk state. */
int daHolhei_c::St_TurnHome_Main() {
    ApproachLinear(mHorzSpeed, 0, FX32_CONST(2));
    if (mTurnWait == 0) {
        ApproachAngle(&mPrevAngle.y, mTargetAngY, HOLHEI_TURN_DIV, DEG(2.8125), DEG(1.40625));
        if (AngleDiff(mTargetAngY, mAngle.y) < DEG(1.40625))
            ChangeState(&sWalkState);
    }
    return 1;
}

/* Pick a random facing and a random time on the walk animation. */
int daHolhei_c::St_Walk_Init() {
    mTargetAngY = (short)(((unsigned int)RandomIntInternal(&gActorRng.value) >> 8) << 0xc);
    mStateTimer =
        (short)((((unsigned int)RandomIntInternal(&gActorRng.value) >> 8) & 0x3f) + HOLHEI_WALK_MIN_FRAMES); /* 6 random bits */
    mModel.speed = FX32_ONE;
    mModel.SetAnim((BCA_File *)(gHoruheiWalkAnimationFile.filePtr), ANIM_LOOP, FX32_ONE, 0);
    return 1;
}

/* Walk. A wall or the edge bails out; a player near home pulls Chuckya off
   the path once the chase cooldown has run out. */
int daHolhei_c::St_Walk_Main() {
    /* Zeroed and never read again; the three stores are in the ROM.
       Kept: deleted -> 0x10 shorter; plPos(0, 0, 0) in its place -> frame 8 smaller. */
    Vector3 unused(0, 0, 0);
    Vector3 plPos;
    int r;
    dActor_c *pl;

    Vec3_Dist(&mPos, &mHomePos);

    r = ClassifyObstruction();
    if (r != 0 || mEdgeStop == 1) {
        if (r != HOLHEI_OBSTRUCTION_SLOPE)
            ChangeState(&sWallTurnState);
        else
            ChangeState(&sSlopeTurnState);
        return 1;
    }

    ApproachAngle(&mPrevAngle.y, mTargetAngY, HOLHEI_TURN_DIV, DEG(2.8125), DEG(1.40625));

    mHorzSpeed = FX32_CONST(10);
    pl = ClosestPlayer();

    mMoveSound = Sound::PlayLong(mMoveSound, NCS_SEQARC_SCENE, NCS_SE_SCL_HRU_MOVE, mCamSpacePos, 0);

    if (pl != 0 && mChaseCooldown == 0) {
        Vector3 *pos = &pl->mPos;
        plPos = *pos;

        if (Vec3_Dist(&mHomePos, &plPos) < FX32_CONST(1000)) {
            mHorzSpeed = 0;
            ChangeState(&sChargeState);
        }
        return 1;
    }

    if (mStateTimer == 0)
        ChangeState(&sWalkState);

    return 1;
}

/* Step back to the saved position and pick a new facing toward home. */
int daHolhei_c::St_WallTurn_Init() {
    mPos.x = mPrevPosX;
    mPos.y = mPrevPosY;
    mPos.z = mPrevPosZ;
    mHorzSpeed = 0;
    if (AngleDiff(mTargetAngY, Vec3_HorzAngle(&mPos, &mHomePos)) <= DEG(45))
        mTargetAngY = (s16)(mPrevAngle.y - DEG(22.5));
    else
        mTargetAngY = Vec3_HorzAngle(&mPos, &mHomePos);
    mStateTimer = HOLHEI_WALL_TURN_FRAMES;
    return 1;
}

/* After the timer, either commit the turn into a walk or keep steering. */
int daHolhei_c::St_WallTurn_Main() {
    if (mStateTimer != 0)
        return 1;
    if (mHorzSpeed != 0) {
        if (ClassifyObstruction() != 0 || mEdgeStop == 1) {
            mTargetAngY = (s16)(mPrevAngle.y - DEG(45));
        } else {
            mPrevAngle.y = mTargetAngY;
            ChangeState(&sWalkState);
            mChaseCooldown = HOLHEI_CHASE_COOLDOWN;
            mTargetAngY = mPrevAngle.y;
            return 1;
        }
    }
    if (AngleDiff(mTargetAngY, mAngle.y) < DEG(1.40625))
        mHorzSpeed = FX32_CONST(10);
    ApproachAngle(&mPrevAngle.y, mTargetAngY, HOLHEI_TURN_DIV, DEG(2.8125), DEG(1.40625));
    return 1;
}

/* Stop, and aim the next turn at home. */
int daHolhei_c::St_SlopeTurn_Init() {
    mSpeed.y = 0;
    mTargetAngY = Vec3_HorzAngle(&mPos, &mHomePos);
    mStateTimer = HOLHEI_SLOPE_TURN_FRAMES;
    mHorzSpeed = 0;
    return 1;
}

/* Turn toward mTargetAngY. Facing it starts the walk; otherwise the timer
   is refreshed. When the timer expires, cool down and return to the walk. */
int daHolhei_c::St_SlopeTurn_Main() {
    ApproachAngle(&mPrevAngle.y, mTargetAngY, HOLHEI_TURN_DIV, DEG(2.8125), DEG(1.40625));
    if (AngleDiff(mTargetAngY, mAngle.y) < DEG(1.40625))
        mHorzSpeed = FX32_CONST(10);
    else
        mStateTimer = HOLHEI_SLOPE_TURN_FRAMES;
    if (mStateTimer == 0) {
        mChaseCooldown = HOLHEI_CHASE_COOLDOWN;
        ChangeState(&sWalkState);
    }
    return 1;
}

/* Restart the walk animation with the charge not yet begun. */
int daHolhei_c::St_Charge_Init() {
    mChargeStep = 0;
    mModel.SetAnim((BCA_File *)(gHoruheiWalkAnimationFile.filePtr), ANIM_LOOP, FX32_ONE, 0);
    return 1;
}

/* Charge the player. Step 0 turns, step 1 runs at the saved point, step 2
   gives up once Chuckya has gone past it. */
int daHolhei_c::St_Charge_Main() {
    daPly_c *player;
    int r;
    Vector3 pos;

    player = ClosestPlayer();
    r = ClassifyObstruction();
    if (r != 0 || mEdgeStop == 1) {
        if (r != HOLHEI_OBSTRUCTION_SLOPE)
            ChangeState(&sWallTurnState);
        else
            ChangeState(&sSlopeTurnState);
        return 1;
    }

    if (player == 0)
        return 1;

    {
        const Vector3 &p = player->mPos;
        pos = p;
    }

    if (mChargeStep == 0) {
        mTargetAngY = HorzAngleToCPlayer();
        ApproachAngle(&mPrevAngle.y, mTargetAngY, DEG(0.703125), DEG(2.8125), DEG(5.625));
        if (AngleDiff(mTargetAngY, mAngle.y) < DEG(2.8125)) {
            mHorzSpeed = FX32_CONST(30);
            mChargeStep = 1;
            mChasePos.x = pos.x;
            mChasePos.y = pos.y;
            mChasePos.z = pos.z;
        }
    }

    mMoveSound = Sound::PlayLong(mMoveSound, NCS_SEQARC_SCENE, NCS_SE_SCL_HRU_MOVE, mCamSpacePos, 0);

    {
        int s = mChargeStep;
        if (s != 0) {
            if (s == 1) {
                if (Vec3_Dist(&mPos, &mChasePos) < FX32_CONST(60))
                    mChargeStep = HOLHEI_CHARGE_STEP_ATTACK;
            } else {
                if (Vec3_Dist(&mPos, &mChasePos) > FX32_CONST(200))
                    ChangeState(&sTurnHomeState);
            }
        }
    }
    return 1;
}

/* Nothing to set up: the player's TryGrab has already filled mHeld. */
int daHolhei_c::St_Grabbed_Init() {
    return 1;
}

/* While carried: play the grab animation once, then on release copy the
   holder's facing, mark the cylinder, and hop if param1 is 2. */
int daHolhei_c::St_Grabbed_Main() {
    if (mGrabAnim == 0 && IsFlagSet(this, ACTOR_FLAG_CARRIED)) {
        mModel.SetAnim((BCA_File *)(gHoruheiStruggleAnimationFile.filePtr), ANIM_LOOP, FX32_ONE, 0);
        mGrabAnim = 1;
    }
    if (IsFlagSet(this, ACTOR_FLAG_THROWN) || IsFlagSet(this, ACTOR_FLAG_DROPPED) || !IsFlagSet(this, ACTOR_FLAG_HELD)) {
        dActor_c *held = mHeld;
        mPrevAngle.y = held->mAngle.y;
        mdCc_c.flags |= DCC_CHAR_MOVEMENT;
        ChangeState(&sHolheiThrownState);
        if (mHeld->param1 == PLAYER_CHAR_WARIO) {
            mSpeed.y = FX32_CONST(80);
            mHorzSpeed = FX32_CONST(20);
        }
        mHeld = 0;
    }
    return 1;
}

/* Pop off: gravity, a launch, and a clear of the runtime flags. */
int daHolhei_c::St_Thrown_Init() {
    mVertAccel = -FX32_CONST(4);
    mSpeed.y = FX32_CONST(60);
    mHorzSpeed = FX32_CONST(10);
    mTerminalVelocity = -FX32_CONST(100);
    PlayBank3SoundAtPosition(NCS_SE_SCT_THROW_B, &mCamSpacePos);
    mFlags = 0;
    return 1;
}

/* Below the death plane, or on landing: poof, shake, drop coins, die. */
int daHolhei_c::St_Thrown_Main() {
    Vector3 v[2];
    if (gLevelMinY > mPos.y) {
        KillAndTrackInDeathTable();
        return 1;
    }
    if (mMeshClsn.IsOnGround() != 0) {
        TriplePoofDust();
        KillAndTrackInDeathTable();
        PlayBank3SoundAtPosition(NCS_SE_SCT_HRU_DOWN, &mCamSpacePos);
        gCamera->ShakeFromPoint(&mPos, FX32_CONST(2000));
        v[0].x = mPos.x;
        v[0].y = mPos.y;
        v[0].z = mPos.z;
        v[0].y += FX32_CONST(50);
        v[1].x = mPos.x;
        v[1].y = mPos.y;
        v[1].z = mPos.z;
        SpawnCoins(v[1], mExtraCoinCount + 1, FX32_CONST(10), 0);
    }
    return 1;
}

/* Play the lift animation once, from the top. */
int daHolhei_c::St_Lift_Init() {
    mModel.SetAnim((BCA_File *)(gHoruheiLiftAnimationFile.filePtr), ANIM_PLAY_ONCE, FX32_ONE, 0);
    mChargeStep = 0;
    return 1;
}

/* When the animation finishes, leave this state. */
int daHolhei_c::St_Lift_Main() {
    if (mModel.Finished()) {
        mChargeStep = 0;
        ChangeState(&sLiftLoopState);
    }
    return 1;
}

/* Start an animation, then wait a random few frames facing a random way. */
int daHolhei_c::St_LiftLoop_Init() {
    mModel.SetAnim((BCA_File *)(gHoruheiLiftLoopAnimationFile.filePtr), ANIM_LOOP, FX32_ONE, 0);
    mStateTimer =
        (short)((((unsigned int)RandomIntInternal(&gActorRng.value) >> 8) & 0x1f) + HOLHEI_LIFT_MIN_FRAMES); /* 5 random bits */
    mTargetAngY = (short)(((unsigned int)RandomIntInternal(&gActorRng.value) >> 8) << 0xc);
    return 1;
}

/* Spin, and leave once the timer reaches zero. */
int daHolhei_c::St_LiftLoop_Main() {
    mPrevAngle.y += DEG(7.03);
    if (mStateTimer == 0)
        ChangeState(&sThrowState);
    return 1;
}

/* Play the throw animation once, from the top. */
int daHolhei_c::St_Throw_Init() {
    mModel.SetAnim((BCA_File *)(gHoruheiThrowAnimationFile.filePtr), ANIM_PLAY_ONCE, FX32_ONE, 0);
    return 1;
}

/* On frame 0x14 of the throw animation, launch whoever is held. When the
   animation finishes, clear the cylinder bit and leave. */
int daHolhei_c::St_Throw_Main() {
    if (mHeld != 0 && mModel.WillHitFrame(HOLHEI_THROW_FRAME)) {
        (mHeld)->BeThrown(FX32_CONST(40), FX32_CONST(80), mAngle.y);
        mHeld = 0;
        PlayBank3SoundAtPosition(NCS_SE_SCT_HRU_THROW, &mCamSpacePos);
    }
    if (mModel.Finished()) {
        mdCc_c.flags &= ~DCC_CHAR_MOVEMENT;
        ChangeState(&sTurnHomeState);
    }
    return 1;
}

/* Hit flag 0x10 kills through KillByInvincibleChar. Otherwise, when the
   hitter is a PLAYER (actor 0xbf): with the closest player's bearing more
   than 0x2000 (45 degrees) off Chuckya's facing, hit flag 0x1000 lets the
   hitter try to grab it; within 0x2000, Chuckya tries to grab the hitter
   (GrabbedBy). */
void daHolhei_c::HandleCylinderHit() {
    u32 id;
    dActor_c *a;
    int angle;
    struct Vector3_16 v;

    id = mdCc_c.otherOwner;
    if (id != 0 && (a = dActor_c::FindWithID(id)) != 0 && (mdCc_c.hitFlags & DCC_MEGA_CHARACTER) != 0) {
        v.x = FX32_ONE;
        v.y = 0;
        v.z = 0;
        KillByInvincibleChar(v, *(daPly_c *)a, 0);
        PlayBank3SoundAtPosition(NCS_SE_SCT_HRU_DOWN, &mCamSpacePos);
        return;
    }

    mFlags &= ~ACTOR_FLAG_GRABBABLE;

    id = mdCc_c.otherOwner;
    if (id == 0)
        return;
    a = dActor_c::FindWithID(id);
    if (a == 0)
        return;
    if (!IsPlayerActor(a))
        return;
    daPly_c *player = static_cast<daPly_c *>(a);
    angle = HorzAngleToCPlayer();
    angle = AngleDiff(angle, mAngle.y);
    if (angle > DEG(45)) {
        if ((mdCc_c.hitFlags & DCC_GRAB) == 0)
            return;
        mFlags |= ACTOR_FLAG_GRABBABLE;
        if (player->TryGrab(*this) == 0)
            return;
        mHeld = player;
        mdCc_c.flags |= DCC_CHAR_MOVEMENT;
        mHorzSpeed = 0;
        ChangeState(&sGrabbedState);
        return;
    }
    if ((player)->GrabbedBy(this) == 0)
        return;
    mHeld = player;
    mHorzSpeed = 0;
    ChangeState(&sLiftState);
}

/* 1 on a wall, 2 on a slope steeper than 0x1000, else 0. */
int daHolhei_c::ClassifyObstruction() {
    Vector3 v;
    short slope = 0;
    if (mMeshClsn.IsOnGround()) {
        dBgPi *floor = mMeshClsn.GetFloorResult();
        floor->surface.CopyNormalTo(v);
        slope = GetPitchAlongHeading(&v, mAngle.y);
    }
    if (mMeshClsn.IsOnWall())
        return 1;
    if (slope < 0)
        slope = (short)-slope;
    if (slope > HOLHEI_MAX_SLOPE)
        return HOLHEI_OBSTRUCTION_SLOPE;
    return 0;
}
