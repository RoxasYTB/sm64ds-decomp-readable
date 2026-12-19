//cpp
/* InitResources is the key function, so this TU emits the vtable; both destructor variants are
 * inline. common.h comes before daChair_c.h so the shadow-matrix copy
 * stays twelve words.
 */
// What stays, and why:
// - The extern "C" block holds the arm9 helpers that have no shared header
//   (Vec3_Sub, VEC_Add, AngleDiff,
//   Matrix4x3_FromRotationZXYExt).
//   UpdateContinuous. PlayBank3SoundAt is Sound.h's bank-3 player, one past
//   Sound::PlayBank3.
// - The wall normal goes through the CopyNormalTo reference pun. Vec3 POD
//   twins (player copy, diff, normal, hurt pos): a Vector3 local emits its
//   destructor call. Copying player->mPos.x field by field changes State2's
//   size.
// - g_profile_CHAIR is not in this TU. gChairModelFile is the model
//   handle.

/* Runtime asset handles resolved through the overlay 0 file table. */
enum daChair_c_AssetId { ASSET_CHAIR_BMD = 0x02d0 };

#include "SpawnInfo.h"
#include "common.h"
#include "nitro/fx/fx.h"
#include "daChair_c.h"
#include "SharedFilePtr.h"
#include "SurfaceInfo.h"
#include "daPly_c.h"
#include "dBgCh_Actr.h"
#include "Sound.h"
#include "cstd.h"
#include "Particle__System.h"
#include "ParticleIds.h"
#include "math/CalcLib.h"
#include "math/MtxStack.h"
#include "nitro/fx/fx_trig.h"

/* daChair_c::mState. INIT arms the chair off a nearby Mad Piano; WAIT wobbles
 * until the player comes close, then LAUNCH flies it at the player. A chair
 * the piano bumps goes to TIP_OVER instead. */
#define CHAIR_STATE_INIT 0
#define CHAIR_STATE_WAIT 1
#define CHAIR_STATE_LAUNCH 2
#define CHAIR_STATE_TIP_OVER 3

/* The chair model's shared file, defined at the end of this file so the
 * constructor does not enter .text. Init loads it, Cleanup releases it. */
extern ModelFile gChairModelFile;

/* Actor IDs from the ROM's actor table. */
enum ChairActorId {
    kPianoActorId = 0xf9, /* Mad Piano; State0 arms off it */
    kPlayerActorId = 0xbf,
};

/* Sound IDs, named by the state that plays them. */
enum ChairSfxId {
    kSfxWobble = 0x5f, /* State1: chair rocks the other way */
    kSfxWindup = 0x5c, /* State2: wind-up ends */
    kSfxHop = 0x5d,    /* State2: hop timer expires, aims at the player */
};

#define CHAIR_SHADOW_ALPHA 0xf
#define CHAIR_TIP_START_LEFT 0xfa24 /* -0x5dc as an unsigned 16-bit value */
#define CHAIR_TIP_START_RIGHT 0x5dc
#define CHAIR_WOBBLE_PERIOD_BIT 8 /* mStateTimer bit that alternates the wobble direction */
#define CHAIR_WOBBLE_STEP 4
#define CHAIR_WOBBLE_ANGLE 0x32 /* wobble angle per wobble step */
#define CHAIR_WOBBLE_FRAMES 30
#define CHAIR_STATE_VALUE2_START 0xc8
#define CHAIR_ACTION_FRAMES 40
#define CHAIR_SWING_ACCEL 0x14 /* ApproachStateValue: velocity change per frame towards the target angle */
#define CHAIR_BRAKE_MULT 2 /* ApproachStateValue: braking is twice the push while moving away from the target */
#define CHAIR_WINDUP_TILT (-0xfa0) /* target pitch (mAngle.x) the chair leans back to before launch */
#define CHAIR_WINDUP_SNAP_SPEED 0xc8 /* the windup tilt snaps to its target when crossed slower than this per frame */
#define CHAIR_TIP_SNAP_SPEED 0xfa0 /* same for the tipping angle in State3 */
#define CHAIR_WINDUP_END 70
#define CHAIR_WINDUP_RISE_END 50 /* mSpeed.y is 6.0 before this frame, 0 after */
#define CHAIR_SPIN_FRAMES 20
#define CHAIR_SPIN_STEP 0x2710
#define CHAIR_OFFSET_SCALE 0x50
#define CHAIR_LIFT_SCALE 0x28

/* local extern: arm9 C helpers with no shared header yet. Vec3_Sub takes the
   shared Vector3 interface; this TU keeps NitroSDK VecFx32 views. */
extern "C" {
int AngleDiff(int a, int b);
}

/* CHAIR registry factory. */
daChair_c *daChair_c_classInit(void) {
    return new daChair_c();
}

s32 daChair_c::InitResources() {
    BMD_File *file = dExtSimpleModel_c::LoadFile(gChairModelFile);
    mModel.SetFile(file, 1, -1);
    mShadowModel.InitCylinder();
    mWithMeshClsn.Init(this, FX32_CONST(50), FX32_CONST(100), 0, 0);
    mClsnOffset.x = 0;
    mClsnOffset.y = 0;
    mClsnOffset.z = 0;
    mCylinder.Init(this, mClsnOffset, FX32_CONST(50), FX32_CONST(100), DCC_CHAR_PROJECTILE | DCC_ENEMY, 0);
    mState = CHAIR_STATE_INIT;
    mHomePos.x = mPos.x;
    mHomePos.y = mPos.y;
    mHomePos.z = mPos.z;
    mShadowMat = IDENTITY_MATRIX4X3;
    return 1;
}

s32 daChair_c::Behavior() {
    MakeVanishLuigiWorkByPtr(&mCylinder);
    switch (mState) {
    case CHAIR_STATE_INIT:
        State0();
        break;
    case CHAIR_STATE_WAIT:
        State1();
        break;
    case CHAIR_STATE_LAUNCH:
        State2();
        break;
    case CHAIR_STATE_TIP_OVER:
        State3();
        break;
    }
    UpdateModel();
    mCylinder.Clear();
    mCylinder.SetPosRelativeToActor(mClsnOffset);
    mCylinder.Update();
    return 1;
}

s32 daChair_c::Render() {
    mModel.Render(0);
    return 1;
}

s32 daChair_c::CleanupResources() {
    gChairModelFile.Release();
    return 1;
}

void daChair_c::UpdateModel() {
    Matrix4x3_FromRotationZXYExt(&mModel.mat4x3, mAngle.x, mAngle.y, mAngle.z);
    mModel.mat4x3.t.x = mPos.x >> 3;
    mModel.mat4x3.t.y = mPos.y >> 3;
    mModel.mat4x3.t.z = mPos.z >> 3;
    mShadowMat.t.x = mPos.x >> 3;
    mShadowMat.t.y = mHomePos.y >> 3;
    mShadowMat.t.z = mPos.z >> 3;
    DropShadowRadHeight(mShadowModel, mShadowMat, FX32_CONST(50), FX32_CONST(30), CHAIR_SHADOW_ALPHA);
}

void daChair_c::Break() {
    Particle::System::NewSimple(kPtclChairBreakA, mPos.x, mPos.y, mPos.z);
    Particle::System::NewSimple(kPtclChairBreakB, mPos.x, mPos.y, mPos.z);
    PoofDust();
    MarkForDestruction();
}

/* One step of a spring-like approach of the angle *pos to target, with velocity *vel.
   The angle moves by the velocity; when it reaches the target, or crosses it while the
   speed is below thresh, it snaps to the target, stops, and 1 is returned. Otherwise the
   velocity gains accel towards the target, multiplied by mult while it still points away
   from the target (the braking is mult times stronger than the push). */
int daChair_c::ApproachStateValue(s16 *pos, s16 *vel, s32 target, s16 thresh, s16 accel, s16 mult) {
    short old = pos[0];
    pos[0] = old + vel[0];
    short now = pos[0];
    if (now == target ||
        ((now - target) * (old - target) < 0 && vel[0] > -thresh && vel[0] < thresh)) {
        pos[0] = target;
        vel[0] = 0;
        return 1;
    }
    if (now >= target)
        accel = -accel;
    if (vel[0] * accel < 0)
        accel *= mult;
    vel[0] += accel;
    return 0;
}

void daChair_c::State0() {
    dActor_c *piano;

    mState = CHAIR_STATE_WAIT;
    mActionTimer = 1;
    mTargetAngle = 0;
    mStateValue0 = 0;
    mStateValue1 = 0;
    mStateValue2 = 0;
    /* The chair arms off the Mad Piano. */
    piano = dActor_c::FindWithActorID(kPianoActorId, 0);
    mTargetID = 0;
    if (piano == 0)
        return;
    if (Vec3_Dist(&mPos, &piano->mPos) < FX32_CONST(300)) {
        mTargetID = piano->uniqueID;
        mActionTimer = 0;
    }
}

void daChair_c::State1() {
    Vector3 targetPos;
    dActor_c *target;
    short delta;
    daPly_c *player;
    int wobble;
    Vector3 *av;

    target = dActor_c::FindWithID(mTargetID);
    if (target != 0) {
        /* The three words are loaded before either Vec3 call. */
        av = &target->mPos;
        targetPos.x = av->x;
        targetPos.y = av->y;
        targetPos.z = av->z;
        if (Vec3_Dist(&mPos, &targetPos) >= FX32_CONST(250))
            return;
        delta = (Vec3_HorzAngle(&mPos, &targetPos) - mAngle.y + DEG(45));
        if (delta & 0x4000) /* bit 14 of the angle: 90-degree steps */ {
            mTrackedAngle = &mAngle.z;
            if (delta > 0)
                mTargetAngle = DEG(90);
            else
                mTargetAngle = -DEG(90);
        } else {
            mTrackedAngle = &mAngle.x;
            if (delta < 0)
                mTargetAngle = DEG(123.75);
            else
                mTargetAngle = -DEG(90);
        }
        if (mTargetAngle < 0)
            mStateValue0 = CHAIR_TIP_START_LEFT;
        else
            mStateValue0 = CHAIR_TIP_START_RIGHT;
        mState = CHAIR_STATE_TIP_OVER;
        return;
    }

    if (mActionTimer != 0) {
        player = ClosestPlayer();
        if (player != 0) {
            if (Vec3_Dist(&mPos, &player->mPos) < FX32_CONST(500))
                mActionTimer = 0;
        }
        mStateTimer = 0;
        return;
    }

    mStateTimer++;
    if (mStateTimer & CHAIR_WOBBLE_PERIOD_BIT) {
        if (mAngle.x >= 0) {
            wobble = -CHAIR_WOBBLE_STEP;
        } else {
            PlayBank3SoundAt(kSfxWobble, &mCamSpacePos);
            wobble = CHAIR_WOBBLE_STEP;
        }
        mPos.x -= wobble << 12;
        mPos.z -= wobble << 12;
        mAngle.z = (wobble * CHAIR_WOBBLE_ANGLE);
        mAngle.x = mAngle.z;
    } else {
        mAngle.z = 0;
        mAngle.x = mAngle.z;
    }

    if (mStateTimer < CHAIR_WOBBLE_FRAMES)
        return;
    mState = CHAIR_STATE_LAUNCH;
    mStateValue0 = 0;
    mStateValue1 = 0;
    mStateValue2 = CHAIR_STATE_VALUE2_START;
    mActionTimer = CHAIR_ACTION_FRAMES;
    mStateTimer = 0;
}

void daChair_c::State2() {
    dBgCh_Actr_UpdateContinuous_Veneer(&mWithMeshClsn);
    mStateTimer++;

    if (mStateTimer <= CHAIR_WINDUP_END) {
        if (mStateTimer < CHAIR_WINDUP_RISE_END)
            mSpeed.y = FX32_CONST(6);
        else
            mSpeed.y = 0;
        ApproachStateValue(&mAngle.x, &mStateValue0, CHAIR_WINDUP_TILT, CHAIR_WINDUP_SNAP_SPEED, CHAIR_SWING_ACCEL, CHAIR_BRAKE_MULT);
        ApproachStateValue(&mAngle.z, &mStateValue2, 0, 0 /* snaps only on an exact hit */, CHAIR_SWING_ACCEL, 1 /* no extra braking */);
        if (mStateTimer == CHAIR_WINDUP_END)
            PlayBank3SoundAt(kSfxWindup, &mCamSpacePos);
    } else {
        if (mActionTimer != 0) {
            mActionTimer--;
            if (mActionTimer == 0) {
                dActor_c *player;
                VecFx32 *pp;
                Vector3 playerPos;
                Vector3 diff;
                s32 reach;
                PlayBank3SoundAt(kSfxHop, &mCamSpacePos);
                player = ClosestPlayer();
                if (player == 0)
                    return;
                /* Copied through a plain vector. Copying player->mPos.x
                 * field by field changes the code size. */
                pp = (VecFx32 *)&player->mPos;
                playerPos.x = pp->x;
                playerPos.y = pp->y;
                playerPos.z = pp->z;
                Vec3_Sub(&diff, &playerPos, &mPos);
                mPrevAngle.y = cstd::atan2(diff.x, diff.z);
                mPrevAngle.x = cstd::atan2(diff.y, Vec3_HorzLen(&diff)) * -1;
                /* mSpeed.x / mSpeed.z: lateral velocity beside mSpeed.y. */
                reach = FX_MUL(FX_CosIdx((u16)mPrevAngle.x >> 4), FX32_CONST(50));
                mSpeed.x = FX_MUL(reach, FX_SinIdx((u16)mPrevAngle.y >> 4));
                mSpeed.y = FX_MUL(FX_SinIdx((u16)mPrevAngle.x >> 4), -FX32_CONST(50));
                mSpeed.z = FX_MUL(reach, FX_CosIdx((u16)mPrevAngle.y >> 4));
            } else {
                if (mActionTimer > CHAIR_SPIN_FRAMES) {
                    mAngle.y += CHAIR_SPIN_STEP;
                }
            }
        } else {
            if (mWithMeshClsn.IsOnGround() != 0) {
                Break();
            } else if (mWithMeshClsn.IsOnWall() != 0) {
                dBgPi *wall = mWithMeshClsn.GetWallResult();
                VecFx32 normal;
                wall->surface.CopyNormalTo((Vector3 &)normal);
                if (GetSubtraction(mPrevAngle.y, cstd::atan2(normal.x, normal.z)) > DEG(90))
                    Break();
            }
        }
    }

    VEC_Add(&mPos, &mSpeed, &mPos);

    {
        u32 id = mCylinder.otherOwner;
        dActor_c *actor;
        int isPlayer;
        if (id == 0)
            return;
        actor = dActor_c::FindWithID(id);
        if (actor == 0)
            return;
        /* Direct comparison drops the ROM's store-then-load. */
        isPlayer = (actor->actorID == kPlayerActorId);
        if (isPlayer == 0)
            return;
        isPlayer = ((daPly_c *)actor)->mIsVanish;
        if (isPlayer != 0)
            return;
        {
            Vector3 pos;
            pos.x = mPos.x;
            pos.y = mPos.y;
            pos.z = mPos.z;
            ((daPly_c *)actor)->Hurt(pos, 2, FX32_CONST(12), 1, 0, 1); /* second argument: hurt strength, above 1 plays the damage voice */
        }
    }
}

void daChair_c::State3() {
    s16 *tracked = mTrackedAngle;
    int angle;
    s16 *ip;
    s16 sample;
    s16 wrapped;
    int offset;

    ApproachStateValue(tracked, &mStateValue0, mTargetAngle, CHAIR_TIP_SNAP_SPEED, CHAIR_SWING_ACCEL, CHAIR_BRAKE_MULT);
    angle = AngleDiff(*mTrackedAngle, 0);
    ip = mTrackedAngle;
    sample = FX_SinIdx((u16)*ip >> 4);
    wrapped = angle;
    offset = sample * CHAIR_OFFSET_SCALE;
    if (ip != &mAngle.x) {
        mClsnOffset.x = -offset;
        mClsnOffset.y = 0;
        mClsnOffset.z = 0;
    } else {
        mClsnOffset.x = 0;
        mClsnOffset.y = 0;
        mClsnOffset.z = offset;
    }
    if (wrapped >= DEG(90)) {
        s16 past = (wrapped - DEG(90));
        s16 tip = FX_SinIdx((u16)past >> 4);
        mPos.y = tip * CHAIR_LIFT_SCALE + (mHomePos.y + FX32_CONST(40));
    } else {
        s16 tip = FX_SinIdx((u16)wrapped >> 4);
        mPos.y = tip * CHAIR_LIFT_SCALE + mHomePos.y;
    }
}

ModelFile gChairModelFile(ASSET_CHAIR_BMD);

extern "C" SpawnInfo<daChair_c> g_profile_CHAIR = {
    daChair_c_classInit, 326, 326, 0x00000002, 0x00064000, 0x00064000, 0x01000000, 0x01000000};

#pragma explicit_zero_data on
extern "C" u32 sChairZeroData[4] = {0, 0, 0, 0};
#pragma explicit_zero_data off

extern "C" {
u32 sChairBssTail[7];
}
