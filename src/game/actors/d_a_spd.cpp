//cpp
/* Source is REVERSE of ROM order (highest address first). Do not reorder.
 *
 * deslop leftovers:
 *  - The state handlers and helpers carry coined names read off their bodies
 *    and the state table; no original names are recovered. SetState was
 *    Scuttlebug_SetState.
 *  - The position temporaries are Vector3 (measured: same object as the old
 *    POD twin).
 *  - The extern "C" preamble is hand-spelt: Vector3 parameters are written
 *    as pointers where the true types break the register convention.
 */

/* Runtime asset handles resolved through the overlay 0 file table. */
enum Scuttlebug_AssetId {
    ASSET_SPIDER_BMD = 0x0425,
    ASSET_SPIDER_WALK_BCA = 0x0426
};

#include "common.h"
#include "ParticleIds.h"
#include "daSpd_c.h"
#include "dBgCh_Gnd.h"
#include "daPly_c.h"
#include "SharedFilePtr.h"
#include "dExtFrameCtrl_c.h"
#include "nitro/fx/fx.h"
#include "nitro/fx/fx_trig.h"
#include "Sound.h"
#include "Particle__System.h"
#include "math/Approach.h"
#include "nitro/fx/fx_cp.h"
#include "math/CalcLib.h"
#include "math/MtxStack.h"
#include "sound_data.h"

/* Timer lengths and thresholds, named after the function and the timer member they belong to. */
#define SPD_INIT_RESOURCES_TIMER_FRAMES 60
#define SPD_ST_WAIT_INIT_TIMER_FRAMES 30
#define SPD_ST_LEAP_MAIN_TIMER_FRAMES 60
#define SPD_ST_RECOIL_MAIN_TIMER_FRAMES 60
#define SPD_ST_KNOCKED_AWAY_INIT_TIMER_FRAMES 45

/* Collider masks: hit flags this actor reacts to / tests for (see DCC_* in dCc_c.h). */
#define SPD_VULN_FLAGS (DCC_MEGA_CHARACTER | DCC_GROUND_POUND | DCC_PUNCH | DCC_KICK | DCC_BREAKDANCE | DCC_SLIDE_KICK | DCC_DIVE | DCC_EGG | DCC_EXPLOSION | DCC_YOSHI_TONGUE | DCC_FIRE | 0x20800)
#define SPD_HIT_MASK (DCC_GROUND_POUND | DCC_PUNCH | DCC_KICK | DCC_BREAKDANCE | DCC_SLIDE_KICK | DCC_DIVE | DCC_EGG | DCC_EXPLOSION | DCC_FIRE | 0x20800)

/* Opacity (0..31) of the drop shadow. */
#define SPD_SHADOW_ALPHA 15

/* mState values, named after the function that enters each one. */
#define STATE_WAIT 0
#define STATE_DROP 1
#define STATE_WALK 2
#define STATE_LEAP 3
#define STATE_RECOIL 4
#define STATE_RETURN 5
#define STATE_EATEN 6
#define STATE_SPIT 7
#define STATE_KNOCKED_AWAY 8

/* dActor_c::mFlags bits, after the bit table in include/dActor_c.h. */
#define MFLAG_CLIP_BEHAVIOR 0x1
#define MFLAG_YOSHI_MOUTH_A 0x20000
#define MFLAG_YOSHI_MOUTH_B 0x40000
#define SPD_PROFILE_FLAG_10000000 0x10000000 /* profile-authored mFlags bit (consumer not recovered), cleared while waiting and set once it walks */
#define SPD_PROFILE_FLAG_80000 0x80000 /* mFlags bit cleared when it is spat out (unrecovered; the Yoshi-mouth bits are 0x20000 and 0x40000) */
#define SPD_PERCENT 100
#define SPD_COIN_COUNT 3 /* mCoinCount: coins it pays out when killed */
#define SPD_DROP_BOUNCE_PERCENT 40 /* the drop bounce keeps this share of the fall speed */
#define SPD_SPIT_BOUNCE_PERCENT 60 /* the spat-out bounce keeps this share */
#define SPD_WALK_TURN_RATE 0x2bc /* angle units per frame it turns while walking and returning */
#define SPD_FOOT_FRAME_B 8 /* walk-animation frames on which a foot comes down (and frame 0) */
#define SPD_FOOT_FRAME_C 0x17
#define SPD_FOOT_FRAME_D 0x1f
#define SPD_STEP_WINDOW 2 /* the leap's footstep sound plays within this many frames of each foot-down frame */
#define SPD_LEAP_FOOT_B 8 /* first frames of the leap animation's three later windows */
#define SPD_LEAP_FOOT_C 0x18
#define SPD_LEAP_FOOT_D 0x20


/* Actor ids, from symbols/actor_debug_names.tsv. */
#define ACTOR_PLAYER 191

/* ------------------------------------------------------------------------
 * Local value shapes carried from the legacy one-function files.
 * ------------------------------------------------------------------------ */


typedef int (daSpd_c::*PMF)();

typedef struct { PMF enter, run; } ScuttlebugStateRow;

/* ------------------------------------------------------------------------
 * ABI imports.  One declaration per symbol, hand-reconciled: the generated
 * preamble carried these names with contradictory spellings from thirty-odd
 * source files.  By-value Vector3 parameters are spelt as pointers on
 * purpose -- the true type is passed differently and breaks the register
 * convention.
 * ------------------------------------------------------------------------ */

extern "C" int AngleDiff(int a, int b);

void PlayBank3SoundAtPosition(unsigned int id, const Vector3 *pos);

/* dBgCh_Actr::Init's last two parameters are Vector3_16* (the S5_
 * back-references the pointer type). */

/* Intra-TU forward declarations.  mwccarm lays .text down in reverse source
 * order, so this file is written ROM-descending and nearly every intra-TU call
 * is a forward reference. */

/* ------------------------------------------------------------------------
 * The model handle, the animation handle and the state table's eighteen
 * member pointers (nine {enter, run} rows), in static-initializer order:
 * the initializer constructs each handle, registers its destructor, then
 * copies the pointers from .data. InitResources feeds the model to
 * dExtSimpleModel_c::LoadFile and the animation to dExtFrameCtrl_c::LoadFile.
 * ------------------------------------------------------------------------ */
ModelFile gSpiderModelFile(ASSET_SPIDER_BMD);          /* model */
AnimFile gSpiderWalkAnimationFile(ASSET_SPIDER_WALK_BCA); /* anim  */

/* The member pointers the initializer copies into the table. Each record is one
   eight-byte {fn, adj} pair. */
PMF sSpdStates[18] = {
    &daSpd_c::St_Wait_Init,   &daSpd_c::St_Wait_Main,        &daSpd_c::St_Drop_Init,
    &daSpd_c::St_Drop_Main,   &daSpd_c::St_Walk_Init,        &daSpd_c::St_Walk_Main,
    &daSpd_c::St_Leap_Init,   &daSpd_c::St_Leap_Main,        &daSpd_c::St_Recoil_Init,
    &daSpd_c::St_Recoil_Main, &daSpd_c::St_Return_Init,      &daSpd_c::St_Return_Main,
    &daSpd_c::St_Eaten_Init,  &daSpd_c::St_Eaten_Main,       &daSpd_c::St_Spit_Init,
    &daSpd_c::St_Spit_Main,   &daSpd_c::St_KnockedAway_Init, &daSpd_c::St_KnockedAway_Main,
};

daSpd_c *daSpd_c_classInit(void) {
    return new daSpd_c();
}

/* Pays the player mCoinCount coins (a cap coin if Yoshi is wearing the cap,
 * an egg coin otherwise). A child (param1 != 0) resets; the original dies. */

void daSpd_c::OnTurnIntoEgg(daPly_c &player) {
    if (player.IsCollectingCap())
        GivePlayerCoins(player, mCoinCount, 0);
    else
        player.RegisterEggCoinCount(mCoinCount, 0, 0);
    if (param1 != 0) {
        mCoinCount = 0;
        mFlags &= ~MFLAG_YOSHI_MOUTH_B;
        SetState(STATE_WAIT);
    } else {
        MarkForDestruction();
    }
}

int daSpd_c::InitResources() {
    BMD_File *mf = dExtSimpleModel_c::LoadFile(gSpiderModelFile);
    mAnmModel.SetFile(mf, 1, -1);
    dExtFrameCtrl_c::LoadFile(gSpiderWalkAnimationFile);
    if (mShadowModel.InitCylinder() == 0)
        return 0;
    mdCcAc_c.Init(this, FX32_CONST(70), FX32_CONST(100), DCC_ENEMY, SPD_VULN_FLAGS);
    mWithMeshClsn.Init(this, FX32_CONST(80), FX32_CONST(80), (Vector3_16 *)0, (Vector3_16 *)0);
    mWithMeshClsn.StartDetectingWater();
    mHome.x = mPos.x;
    mHome.y = mPos.y;
    mHome.z = mPos.z;
    mHomeAngleY = mAngle.y;
    mAnchor.x = mPos.x;
    mAnchor.y = mPos.y;
    mAnchor.z = mPos.z;
    if (param1 != 0)
        SetState(STATE_WAIT);
    else
        SetState(STATE_WALK);
    mCoinCount = SPD_COIN_COUNT;
    mVertAccel = -FX32_CONST(2);
    mTerminalVelocity = -FX32_CONST(60);
    mScale.x = FX32_ONE;
    mScale.y = FX32_ONE;
    mScale.z = FX32_ONE;
    mEatingPlayer = 0;
    mTimer = SPD_INIT_RESOURCES_TIMER_FRAMES;
    mShadowMtx = IDENTITY_MATRIX4X3;
    UpdateModelAndShadow();
    return 1;
}

int daSpd_c::Behavior() {
    DecIfAbove0_Short(&mTimer);
    RunState();
    MakeVanishLuigiWork(mdCcAc_c);
    if (mWithMeshClsn.GetResultFlag1() &&
        mWithMeshClsn.TouchesWater()) {
        KillWithCoins();
    }
    UpdateModelAndShadow();
    return 1;
}

static inline int IsInYoshiMouth(dActor_c *actor) {
    return (actor->mFlags & MFLAG_YOSHI_MOUTH_B) != 0;
}

int daSpd_c::Render() {
    if (IsInYoshiMouth(this) || !mState)
        return 1;
    /* dExtAnmModel_c slot 5. The call stays virtual. */
    mAnmModel.Render(0);
    return 1;
}

/* Empty: the override exists only to occupy vtable slot 12. */

void daSpd_c::OnPendingDestroy() {}

/* Releases the two shared files. Never touches `this`. */

int daSpd_c::CleanupResources() {
    gSpiderModelFile.Release();
    gSpiderWalkAnimationFile.Release();
    return 1;
}

/* Points mStateRow at one row of the table and tail-calls its entry handler. */

void daSpd_c::SetState(int idx) {
    mStateRow = (ScuttlebugStateRow *)sSpdStates + idx;
    CallStateEnter();
}

void daSpd_c::CallStateEnter() {
    PMF *p = (PMF *)mStateRow;
    (this->**p)();
}

/* Call the state's per-frame handler, one slot further into the row. */

void daSpd_c::RunState() {
    PMF *p = (PMF *)mStateRow + 1;
    (this->**p)();
}

int daSpd_c::St_Wait_Init() {
    int z;
    short ang;

    mFlags = mFlags & ~(SPD_PROFILE_FLAG_10000000 | MFLAG_CLIP_BEHAVIOR);
    mPos.x = mHome.x;
    z = 0;
    mPos.y = mHome.y;
    mPos.z = mHome.z;
    mPrevAngle.y = mHomeAngleY;
    ang = mHomeAngleY;
    mAngle.x = z;
    mAngle.y = ang;
    mAngle.z = z;
    mHorzSpeed = z;
    mTimer = SPD_ST_WAIT_INIT_TIMER_FRAMES;
    mdCcAc_c.Clear();
    mState = STATE_WAIT;
    return 1;
}

int daSpd_c::St_Wait_Main() {
    if (mTimer) return 1;
    if (DistToCPlayer() < FX32_CONST(1500)) SetState(STATE_DROP);
    return 1;
}

int daSpd_c::St_Drop_Init() {
    mVertAccel = -FX32_CONST(4);
    mTerminalVelocity = -FX32_CONST(62);
    mHorzSpeed = FX32_CONST(22);
    mSpeed.y = FX32_CONST(77);
    mAnmModel.SetAnim((BCA_File *)gSpiderWalkAnimationFile.filePtr, ANIM_LOOP, FX32_ONE, 0);
    mAnmModel.speed = FX32_ONE;
    mWithMeshClsn.SetLimMovFlag();
    PlayBank3SoundAt(NCS_SE_SCT_KMO_JUMP, &mCamSpacePos);
    mState = STATE_DROP;
    return 1;
}

int daSpd_c::St_Drop_Main() {
    mAnmModel.Advance();
    UpdatePos(&mdCcAc_c);
    dBgCh_Actr_UpdateDiscreteNoLava_veneer(&mWithMeshClsn);
    if (mWithMeshClsn.JustHitGround()) {
        Vector3 v = mPos;
        v.y += FX32_CONST(40);
        Particle::System::NewSimple(kPtclLandingDust, v.x, v.y, v.z);
        mSpeed.y = mSpeed.y * -SPD_DROP_BOUNCE_PERCENT / SPD_PERCENT;
    } else if (mWithMeshClsn.IsOnGround()) {
        mSpeed.y = 0;
        mWithMeshClsn.ClearLimMovFlag();
        mAnchor.x = mPos.x;
        mAnchor.y = mPos.y;
        mAnchor.z = mPos.z;
        mFlags |= SPD_PROFILE_FLAG_10000000 | MFLAG_CLIP_BEHAVIOR;
        SetState(STATE_WALK);
    }
    CheckInteractions();
    mdCcAc_c.Clear();
    mdCcAc_c.Update();
    return 1;
}

int daSpd_c::St_Walk_Init() {
    if (Vec3_Dist(&mPos, &mAnchor) > FX32_CONST(1500)) {
        SetState(STATE_RETURN);
        return 1;
    }
    mVertAccel = -FX32_CONST(2);
    mTerminalVelocity = -FX32_CONST(60);
    mHorzSpeed = FX32_CONST(4);
    mAnmModel.SetAnim((BCA_File *)gSpiderWalkAnimationFile.filePtr, ANIM_LOOP, FX32_ONE, 0);
    mAnmModel.speed = FX32_ONE;
    mState = STATE_WALK;
    return 1;
}

int daSpd_c::St_Walk_Main() {
    mAngle.y = (short)(mAngle.y + SPD_WALK_TURN_RATE);
    mPrevAngle.y = mAngle.y;
    mAnmModel.Advance();
    unsigned short f = (unsigned short)(mAnmModel.currFrame >> 12);
    if (f == 0 || f == SPD_FOOT_FRAME_B || f == SPD_FOOT_FRAME_C || f == SPD_FOOT_FRAME_D) {
        PlayBank3SoundAt(NCS_SE_SCT_KMO_WALK, &mCamSpacePos);
    }
    TryLeapAtPlayer();
    UpdatePos(&mdCcAc_c);
    UpdateClsnStopAtLedge(&mWithMeshClsn);
    CheckInteractions();
    mdCcAc_c.Clear();
    mdCcAc_c.Update();
    return 1;
}

int daSpd_c::St_Leap_Init() {
    mVertAccel = -FX32_CONST(2);
    mTerminalVelocity = -FX32_CONST(60);
    mHorzSpeed = FX32_CONST(15);
    mSpeed.y = FX32_CONST(18);
    mAngle.y = mLeapAngle;
    mPrevAngle.y = mAngle.y;
    mLeapDist += FX32_CONST(300);
    mAnmModel.SetAnim((BCA_File *)gSpiderWalkAnimationFile.filePtr, ANIM_LOOP, FX32_ONE, 0);
    mAnmModel.speed = FX32_CONST(2.75);
    mAnmModel.currFrame = 0;
    PlayBank3SoundAt(NCS_SE_SCT_KMO_JUMP, &mCamSpacePos);
    mState = STATE_LEAP;
    return 1;
}

int daSpd_c::St_Leap_Main() {
    mAnmModel.Advance();
    mLeapDist -= FX32_CONST(15);
    if (mLeapDist <= 0) {
        mTimer = SPD_ST_LEAP_MAIN_TIMER_FRAMES;
        SetState(STATE_WALK);
    }
    UpdatePos(&mdCcAc_c);
    UpdateClsnStopAtLedge(&mWithMeshClsn);
    CheckInteractions();
    mdCcAc_c.Clear();
    mdCcAc_c.Update();
    if (mWithMeshClsn.IsOnGround() != 0) {
        unsigned int t = (unsigned int)(mAnmModel.currFrame << 4) >> 0x10;
        if ((t <= SPD_STEP_WINDOW) || (t >= SPD_LEAP_FOOT_B && t <= SPD_LEAP_FOOT_B + SPD_STEP_WINDOW) || (t >= SPD_LEAP_FOOT_C && t <= SPD_LEAP_FOOT_C + SPD_STEP_WINDOW) || (t >= SPD_LEAP_FOOT_D && t <= SPD_LEAP_FOOT_D + SPD_STEP_WINDOW)) {
            PlayBank3SoundAt(NCS_SE_SCT_KMO_WALK, &mCamSpacePos);
        }
    }
    return 1;
}

int daSpd_c::St_Recoil_Init() {
    mVertAccel = -FX32_CONST(2);
    mTerminalVelocity = -FX32_CONST(60);
    mHorzSpeed = -FX32_CONST(4);
    mSpeed.y = FX32_CONST(18);
    mAnmModel.SetAnim((BCA_File *)gSpiderWalkAnimationFile.filePtr, ANIM_LOOP, FX32_ONE, 0);
    mAnmModel.speed = FX32_CONST(2.75);
    PlayBank3SoundAt(NCS_SE_SCT_KMO_JUMP, &mCamSpacePos);
    mState = STATE_RECOIL;
    return 1;
}

int daSpd_c::St_Recoil_Main() {
    mAnmModel.Advance();
    if (mWithMeshClsn.IsOnGround()) {
        mTimer = SPD_ST_RECOIL_MAIN_TIMER_FRAMES;
        SetState(STATE_WALK);
    }
    UpdatePos(&mdCcAc_c);
    UpdateClsnStopAtLedge(&mWithMeshClsn);
    CheckInteractions();
    mdCcAc_c.Clear();
    mdCcAc_c.Update();
    return 1;
}

int daSpd_c::St_Return_Init() {
    mVertAccel = -FX32_CONST(2);
    mTerminalVelocity = -FX32_CONST(60);
    mHorzSpeed = FX32_CONST(4);
    mAnmModel.SetAnim((BCA_File *)gSpiderWalkAnimationFile.filePtr, ANIM_LOOP, FX32_ONE, 0);
    mAnmModel.speed = FX32_ONE;
    mState = STATE_RETURN;
    return 1;
}

int daSpd_c::St_Return_Main() {
    short ang = Vec3_HorzAngle(&mPos, &mAnchor);
    ApproachLinear(mAngle.y, ang, SPD_WALK_TURN_RATE);
    mPrevAngle.y = mAngle.y;
    mAnmModel.Advance();
    if (Vec3_Dist(&mPos, &mAnchor) < FX32_CONST(300))
        SetState(STATE_WALK);
    TryLeapAtPlayer();
    UpdatePos(&mdCcAc_c);
    UpdateClsnStopAtLedge(&mWithMeshClsn);
    CheckInteractions();
    mdCcAc_c.Clear();
    mdCcAc_c.Update();
    unsigned short v = (unsigned short)(mAnmModel.currFrame >> 0xc);
    if (v == 0 || v == SPD_FOOT_FRAME_B || v == SPD_FOOT_FRAME_C || v == SPD_FOOT_FRAME_D)
        PlayBank3SoundAt(NCS_SE_SCT_KMO_WALK, &mCamSpacePos);
    return 1;
}

int daSpd_c::St_Eaten_Init() {
    mHorzSpeed = 0;
    mState = STATE_EATEN;
    return 1;
}

static inline int IsFlagSet(dActor_c *actor, u32 bit) {
    return (actor->mFlags & bit) != 0;
}

static inline int IsBeingEaten(dActor_c *actor) {
    return (actor->mFlags & MFLAG_YOSHI_MOUTH_A) != 0;
}

int daSpd_c::St_Eaten_Main() {
    if (IsInYoshiMouth(this)) {
        int *src = &mEatingPlayer->mPos.x;
        mPos.x = src[0];
        mPos.y = src[1];
        mPos.z = src[2];
    }
    if (IsFlagSet(this, ACTOR_FLAG_SPAT_OUT)) {
        SetState(STATE_SPIT);
    } else if (!IsBeingEaten(this) && !IsInYoshiMouth(this)) {
        mEatingPlayer = 0;
        SetState(STATE_WALK);
    }
    mdCcAc_c.Clear();
    return 1;
}

int daSpd_c::St_Spit_Init() {
    mFlags &= ~(SPD_PROFILE_FLAG_80000 | MFLAG_CLIP_BEHAVIOR);
    mHorzSpeed = mEatingPlayer->mHorzSpeed + FX32_CONST(7);
    mSpeed.y = 0;
    mAngle.y = mEatingPlayer->mAngle.y;
    mPrevAngle.y = mAngle.y;
    mPos = mEatingPlayer->mPos;
    mPos.x += FX_MUL(FX_SinIdx((u16)mAngle.y >> 4), FX32_CONST(90));
    mPos.y += FX32_CONST(80);
    mPos.z += FX_MUL(FX_CosIdx((u16)mAngle.y >> 4), FX32_CONST(90));
    Vector3 v(mEatingPlayer->mPos.x, mEatingPlayer->mPos.y + FX32_CONST(80), mEatingPlayer->mPos.z);
    DetectRaycastClsn(v, mPos, 1);
    mEatingPlayer = 0;
    mWithMeshClsn.SetLimMovFlag();
    mState = STATE_SPIT;
    return 1;
}

int daSpd_c::St_Spit_Main() {
    dBgCh_Actr_UpdateDiscreteNoLava_veneer(&mWithMeshClsn);
    mAngle.x = mAngle.x + DEG(22.5);
    if (mWithMeshClsn.JustHitGround()) {
        if (mWithMeshClsn.GetFloorResult()->surface.clps.GetSurfaceType() == SURFACE_TYPE_DEATH_PIT) {
            KillWithCoins();
        } else {
            mSpeed.y = (mSpeed.y * -SPD_SPIT_BOUNCE_PERCENT) / SPD_PERCENT;
        }
    } else if (mWithMeshClsn.IsOnGround()) {
        mSpeed.y = 0;
        mWithMeshClsn.ClearLimMovFlag();
        mFlags |= MFLAG_CLIP_BEHAVIOR;
        short heading = mPrevAngle.y;
        mAngle.x = 0;
        mAngle.y = heading;
        mAngle.z = 0;
        SetState(STATE_WALK);
    }
    UpdatePos(&mdCcAc_c);
    CheckInteractions();
    mdCcAc_c.Clear();
    mdCcAc_c.Update();
    return 1;
}

int daSpd_c::St_KnockedAway_Init() {
    Sound::PlayBank0(NCS_SE_PT_HIT_S, mCamSpacePos);
    mFlags &= ~MFLAG_CLIP_BEHAVIOR;
    mHorzSpeed = FX32_CONST(10);
    mSpeed.y = FX32_CONST(40);
    mTimer = SPD_ST_KNOCKED_AWAY_INIT_TIMER_FRAMES;
    mAnmModel.SetAnim((BCA_File *)gSpiderWalkAnimationFile.filePtr, ANIM_LOOP, FX32_ONE, 0);
    mAnmModel.speed = FX32_CONST(4);
    int yOffset1 = OnAimedAtWithEgg();
    Particle::System::NewSimple(kPtclKnockAwayA, mPos.x, mPos.y + yOffset1, mPos.z);
    int yOffset2 = OnAimedAtWithEgg();
    Particle::System::NewSimple(kPtclKnockAwayB, mPos.x, mPos.y + yOffset2, mPos.z);
    mState = STATE_KNOCKED_AWAY;
    return 1;
}

int daSpd_c::St_KnockedAway_Main() {
    mAngle.x = mAngle.x - DEG(22.5);
    mAnmModel.Advance();
    UpdatePos(&mdCcAc_c);
    dBgCh_Actr_UpdateDiscreteNoLava_veneer(&mWithMeshClsn);
    if (mWithMeshClsn.JustHitGround() != 0 || mTimer == 0)
        KillWithCoins();
    return 1;
}

void daSpd_c::UpdateModelAndShadow() {
    if (IsInYoshiMouth(this)) {
        if (mState == STATE_WAIT)
            return;
    }

    Matrix4x3_FromRotationY(&mAnmModel.mat4x3, mAngle.y);
    mAnmModel.mat4x3.t.x = mPos.x >> 3;
    mAnmModel.mat4x3.t.y = mPos.y >> 3;
    mAnmModel.mat4x3.t.z = mPos.z >> 3;

    if (mAngle.x != 0) {
        gScratchMtx = mAnmModel.mat4x3;
        int y1 = OnAimedAtWithEgg() >> 3;
        Matrix4x3_ApplyInPlaceToTranslation(&gScratchMtx, 0, y1, 0);
        Matrix4x3_ApplyInPlaceToRotationX(&gScratchMtx, mAngle.x);
        int y2 = (-OnAimedAtWithEgg()) >> 3;
        Matrix4x3_ApplyInPlaceToTranslation(&gScratchMtx, 0, y2, 0);
        mAnmModel.mat4x3 = gScratchMtx;
    }

    mShadowMtx.t.x = mPos.x >> 3;
    mShadowMtx.t.y = mPos.y >> 3;
    mShadowMtx.t.z = mPos.z >> 3;

    int dh = (mState == STATE_KNOCKED_AWAY) ? FX32_CONST(400) : FX32_CONST(200);
    DropShadowRadHeight(mShadowModel, mShadowMtx, FX32_CONST(160), dh, SPD_SHADOW_ALPHA);
}

void daSpd_c::KillWithCoins() {
    Vector3 v;
    v.x = mPos.x;
    v.y = mPos.y;
    v.z = mPos.z;
    SpawnCoins(v, mCoinCount, FX32_CONST(15), 0);
    PoofDust();
    PlayBank3SoundAtPosition(NCS_SE_SCT_ENEMYDOWN, &mCamSpacePos);
    if (param1) {
        mCoinCount = 0;
        SetState(STATE_WAIT);
        return;
    }
    MarkForDestruction();
}

void daSpd_c::CheckInteractions() {
    daPly_c *hitPlayer;
    int b;

    if (FindEgg(mdCcAc_c) != 0) {
        Sound::PlayBank0(NCS_SE_PT_HIT_S, mCamSpacePos);
        KillWithCoins();
        return;
    }

    {
        unsigned int id = mdCcAc_c.otherOwner;
        if (id == 0)
            return;
        hitPlayer = (daPly_c *)dActor_c::FindWithID(id);
    }
    if (hitPlayer == 0)
        return;

    b = (hitPlayer->actorID == ACTOR_PLAYER);
    if (b == 0)
        return;

    b = ((mFlags & MFLAG_YOSHI_MOUTH_A) != 0);
    if (b != 0) {
        SetState(STATE_EATEN);
        return;
    }

    if ((mdCcAc_c.hitFlags & SPD_HIT_MASK)
        || hitPlayer->IsOnShell() != 0
        || hitPlayer->mIsMetal != 0) {
        Sound::PlayBank0(NCS_SE_PT_HIT_S, mCamSpacePos);
        KillWithCoins();
        return;
    }

    if (mdCcAc_c.hitFlags & DCC_MEGA_CHARACTER) {
        mPrevAngle.y = Vec3_HorzAngle(&hitPlayer->mPos, &mPos);
        mAngle.y = (short)(mPrevAngle.y + DEG(180));
        hitPlayer->IncMegaKillCount();
        SetState(STATE_KNOCKED_AWAY);
        return;
    }

    if (JumpedOnByPlayer(mdCcAc_c, *hitPlayer) != 0) {
        hitPlayer->Bounce(FX32_CONST(40));
        KillWithCoins();
        return;
    }

    if (mState == STATE_SPIT)
        return;

    {
        Vector3 v;
        v.x = mPos.x;
        v.y = mPos.y;
        v.z = mPos.z;
        if (hitPlayer->Hurt(v, 1, FX32_CONST(12), 1, 0, 1) != 0)
            SetState(STATE_RECOIL);
    }
}

void daSpd_c::UpdateClsnStopAtLedge(dBgCh_Actr *w) {
    dBgCh_Actr_UpdateDiscreteNoLava_veneer(w);
    if (w->IsOnGround()) {
        dBgCh_Gnd rc;
        Vector3 pos(mPos.x, mPos.y + FX32_CONST(30), mPos.z);
        rc.SetObjAndPos(pos, this);
        if (!rc.DetectClsn() || rc.clsnY < mPos.y - FX32_CONST(50)) {
            mHorzSpeed = 0;
            mPos.x = mPrevPos.x;
            mPos.y = mPrevPos.y;
            mPos.z = mPrevPos.z;
        } else {
            Vector3 normal;
            w->GetFloorResult()->surface.CopyNormalTo(normal);
            if (normal.y != 0) {
                mSpeed.y =
                    -(FX_Div(FX_MUL(normal.x, mSpeed.x) + FX_MUL(normal.z, mSpeed.z), normal.y) +
                      FX32_CONST(8));
            }
        }
    }
    if (w->IsOnWall()) {
        Vector3 wallNormal;
        w->GetWallResult()->surface.CopyNormalTo(wallNormal);
    }
}

void daSpd_c::TryLeapAtPlayer() {
    dActor_c *p;
    fx32 d;
    short ang;
    if (mTimer != 0) return;
    p = (dActor_c *)ClosestNonVanishPlayer();
    if (p == 0) return;
    d = Vec3_Dist(&mPos, &p->mPos);
    if (d > FX32_CONST(1500)) return;
    ang = Vec3_HorzAngle(&mPos, &p->mPos);
    if (AngleDiff(ang, mAngle.y) > DEG(1.65))
        return;
    mLeapDist = d;
    mLeapAngle = ang;
    SetState(STATE_LEAP);
}

/* Vtable slot 29. Ignores `this` and returns a constant. */

int daSpd_c::OnAimedAtWithEgg() {
    return FX32_CONST(50);
}

/* Vtable slot 18. First non-inline virtual, so this is the key function:
 * the vtable is emitted with it and externalized (see the banner). */

int daSpd_c::OnYoshiTryEat() {
    return YOSHI_EAT_HOLD;
}
