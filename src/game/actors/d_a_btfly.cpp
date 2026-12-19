//cpp
/* daBtfly_c -- butterfly (actor 0x150) on ov100. Kind 0 is the spawner:
 * State4 releases three more of actor 0x150, and kind 1 turns into a 1-Up
 * (actor 0x114) in State6. Behavior dispatches State0..State7 through
 * sBtflyStates, a pointer-to-member table.
 *
 * `#pragma defer_codegen off` is load-bearing: it emits .text in source
 * order, so this file is ROM-ascending: D1, D0, State7..State0, CleanupResources,
 * OnPendingDestroy, Render, Behavior, InitResources, classInit. Do not reorder the functions without the pragma.
 *
 * One ~daBtfly_c() emits D1 and D0 together. A second hand-mangled D0 beside
 * it is the mwccarm ICE (ELFgen.c:483).
 *
 * deslop leftovers:
 * - State7 mFlutterPhase is a u16: the adds step it as one (ldrh/strh).
 *   The phase load is ldrsh plus a zero-extend shift, so the read goes
 *   through an s16 local (ldrh of the field is 8 bytes shorter).
 * - State7 UpdateContinuous(): WRONG-DEST. ROM calls
 *   dBgCh_Actr_UpdateContinuous_Veneer.
 * - State7 dBgCh_Actr_IsOnCeiling is mClsnFlags & 0x10. No method; IsOnGround is
 *   mFlags & 0x10.
 * - State0: building the angle triple before reading param1 differs by
 *   10 words.
 * - daBtfly_c_classInit and g_profile_BUTTERFLY sit past this text run.
 */

/* Runtime asset handles resolved through the overlay 0 file table. */
enum daBtfly_c_AssetId {
    ASSET_BUTTERFLY_BMD = 0x043a,
    ASSET_BUTTERFLY_FLY_BCA = 0x043b
};

#include "daBtfly_c.h"
#include "types.h"
#include "common.h"
#include "SpawnInfo.h"
#include "decl_common.h"
#include "decl_Actor.h"
#include "SharedFilePtr.h"
#include "daPly_c.h"
#include "nitro/fx/fx.h"
#include "nitro/fx/fx_trig.h"
#include "math/Approach.h"
#include "LevelRng.h"
#include "math/MtxStack.h"
#include "math/CalcLib.h"

/* dActor_c::mFlags bits, after the bit table in include/dActor_c.h. */
#define MFLAG_THINK_WHILE_INVISIBLE 0x10000


/* Actor ids, from symbols/actor_debug_names.tsv. */
#define ACTOR_PLAYER 191
#define ACTOR_ONEUPKINOKO 276
#define ACTOR_BUTTERFLY 336

/* daBtfly_c::mState, the index into sBtflyStates. */
#define BTFLY_STATE_SPAWN_SWARM 0
#define BTFLY_STATE_WAIT 1
#define BTFLY_STATE_FOLLOW_PLAYER 2
#define BTFLY_STATE_RETURN_HOME 3
#define BTFLY_STATE_RELEASE 4
#define BTFLY_STATE_WANDER 5
#define BTFLY_STATE_TRANSFORM 6
#define BTFLY_STATE_BOMB_CHASE 7

/* daBtfly_c::mKind. A BOMB turns into an iron ball that chases the player,
 * a ONE_UP into a 1-Up; a PLAIN one stays a butterfly. */
#define BTFLY_KIND_SWARM 0
#define BTFLY_KIND_ONE_UP 1
#define BTFLY_KIND_BOMB 2
#define BTFLY_KIND_PLAIN 3

/* param1: how many butterflies the swarm holds (low nibble), the group of a
 * released butterfly (bits 4-5), and its kind once picked (bits 6-7). */
#define BTFLY_PARAM_COUNT_MASK 0xf

#define BTFLY_SWARM_SIZE 3 /* a spawner's own butterfly plus two it releases */
#define BTFLY_POS_SHIFT 3
#define BTFLY_SHADOW_ALPHA 0xf
#define BTFLY_FLUTTER_START_FRAMES 120
#define BTFLY_FOLLOW_MAX_FRAMES 157
#define BTFLY_TRANSFORM_FRAMES 20
#define BTFLY_LOOK_FRAMES 110
#define BTFLY_WANDER_TURN_FRAMES 60
#define BTFLY_CLIMB_STEP 0x32 /* a 12-bit random times this spans 0 to 50 units */
#define BTFLY_TURN_RANDOM_RANGE 800
#define BTFLY_BOB_FRAMES 100 /* period of the vertical bob in mStateTimer frames */
#define BTFLY_ACTIVE_RANGE 1500 /* IsPlayerInRange units: farther than this it is removed */
#define BTFLY_RETURN_RANGE 3000
#define BTFLY_WAKE_RANGE 1000
#define BTFLY_PARAM_GROUP_MASK 0x30
#define BTFLY_GROUP_PLAIN 0x10
#define BTFLY_GROUP_BOMB 0x20
#define BTFLY_PARAM_KIND_MASK 0xc0

/* Lays .text down in source order (see the note at the top). */
#pragma defer_codegen off

typedef void (daBtfly_c::*ButterflyState)();

/* File-scope objects at the end of this file construct the two resource
 * handles (model file 0x43a, animation file 0x43b) and fill the eight-entry
 * state table. mwcc emits __sinit_d_a_btfly.cpp from those definitions. */

extern "C" {
/* Init LoadFile: ov002 BMD shared with the other small fauna, this overlay's
 * BCA, the still-model BMD, and the animated-model BMD. Cleanup Release. */
extern ModelFile gOneUpMushroomModelFile;
extern AnimFile gButterflyFlyAnimationFile;
extern ModelFile gIronBallModelFile;
extern ModelFile gButterflyModelFile;
extern ButterflyState sBtflyStates[];

}
s16 Vec3_VertAngle(const Vector3 *v1, const Vector3 *v0);

/* One ~daBtfly_c() emits both D1 and D0. */
daBtfly_c::~daBtfly_c()
{
}

static inline int IsPlayerActor(dActor_c *actor) {
    return actor->actorID == ACTOR_PLAYER;
}

void daBtfly_c::State7()
{
    int hasContact;
    int v;

    /* The phase is read as a signed angle, then indexed as unsigned: a
     * single (u16) read shortens State7 by 8 bytes. */
    if (mStateTimer > BTFLY_FLUTTER_START_FRAMES) {
        s16 phase = mFlutterPhase;
        v = FX_MUL(FX_CosIdx((u16)phase >> 4), FX32_CONST(0.0398));
        if (v > 0) {
            v = FX_MUL(v, FX32_CONST(4.5));
            mFlutterPhase += DEG(54.93);
        } else {
            mFlutterPhase += DEG(21.973);
        }
        mScale += v;
    }

    ApproachLinear(mHorzSpeed, FX32_CONST(20), FX32_ONE);

    daPly_c *player = ClosestPlayer();
    if (player != 0) {
        ApproachLinear(mPrevAngle.y, HorzAngleToCPlayer(), DEG(4.395));
        ApproachLinear(mPrevAngle.x, Vec3_VertAngle(&mPos, &player->mPos), DEG(4.395));
    }

    dBgCh_Actr_UpdateContinuous_Veneer(&mWithMeshClsn);

    {
        int noId = (mdCcAcPos_c.otherOwner == 0);
        hasContact = (noId == 0);
    }
    /* mClsnFlags & 0x10 is dBgCh_Actr_IsOnCeiling. No accessor; IsOnGround is mFlags & 0x10. */
    if (hasContact || mWithMeshClsn.IsOnWall() || mWithMeshClsn.IsOnGround() ||
        dBgCh_Actr_IsOnCeiling(&mWithMeshClsn) || mStateTimer > BTFLY_FOLLOW_MAX_FRAMES) {
        if (hasContact != 0) {
            dActor_c *hit = dActor_c::FindWithID(mdCcAcPos_c.otherOwner);
            if (hit != 0) {
                if (IsPlayerActor(hit)) {
                    Vector3 pos;
                    pos.x = mPos.x;
                    pos.y = mPos.y;
                    pos.z = mPos.z;
                    ((daPly_c *)hit)->Hurt(pos, 2, FX32_CONST(12), 1, 0, 1); /* second argument: hurt strength, above 1 plays the damage voice */
                }
            }
        }

        TriplePoofDust();
        MarkForDestruction();
    }

    mdCcAcPos_c.Clear();
    {
        Vector3 off;
        off.x = 0;
        off.y = -FX32_CONST(50);
        off.z = 0;
        mdCcAcPos_c.SetPosRelativeToActor(off);
    }
    mdCcAcPos_c.Update();
}

void daBtfly_c::State6()
{
    if (mStateTimer == BTFLY_TRANSFORM_FRAMES) {
        if (mKind != BTFLY_KIND_ONE_UP) {
            mScale = 0;
            mUseAnimModel = 0;
            return;
        }
        dActor_c::Spawn(ACTOR_ONEUPKINOKO, 0, mPos, 0, mAreaId, -1);
        MarkForDestruction();
        return;
    }
    if (mStateTimer <= BTFLY_TRANSFORM_FRAMES)
        return;
    mScale += FX32_CONST(0.0156);
    if (mScale < FX32_CONST(0.5))
        return;
    SetRanges(FX32_CONST(50), FX32_CONST(50), FX32_CONST(4096), FX32_CONST(800));
    mFlutterPhase = 0;
    mStateTimer = 0;
    mState = BTFLY_STATE_BOMB_CHASE;
}

void daBtfly_c::State5()
{
    s16 hAngle;

    if (!IsPlayerInRange(BTFLY_ACTIVE_RANGE)) {
        MarkForDestruction();
        return;
    }

    if (mStateTimer > BTFLY_LOOK_FRAMES && DistToCPlayer() < FX32_CONST(200) && (unsigned char)(mKind + (0x100 - BTFLY_KIND_ONE_UP)) <= 1) { /* 0x100: u8 wrap, kind ONE_UP or the next one */
        mHorzSpeed = 0;
        mStateTimer = 0;
        mState = BTFLY_STATE_TRANSFORM;
        mFlags &= ~MFLAG_THINK_WHILE_INVISIBLE;
    } else {
        ApproachLinear(mHorzSpeed, FX32_CONST(8), FX32_CONST(0.5));
    }

    if (mStateTimer >= BTFLY_WANDER_TURN_FRAMES)
        hAngle = mWanderAngle;
    else
        hAngle = Vec3_HorzAngle(&mPos, &mHomePos);

    {
        s16 target;
        if (mPos.y <
            mHomePos.y +
                (int)(((unsigned)RandomIntInternal(&gActorRng.value) >> 16 & 0xfff) * BTFLY_CLIMB_STEP + /* 12 random bits: 0 to 50 units after the multiply */
                      FX32_CONST(50)))
            target = -DEG(45);
        else
            target = DEG(45);
        ApproachLinear(mPrevAngle.x, target, DEG(2.197));
    }

    ApproachLinear(
        mPrevAngle.y, hAngle,
        (s16)((((unsigned)RandomIntInternal(&gActorRng.value) >> 16) % BTFLY_TURN_RANDOM_RANGE) + DEG(2.197)));
}

void daBtfly_c::State4()
{
    int typ = param1 & 0xff; /* param1's low byte */
    if ((typ & BTFLY_PARAM_KIND_MASK) != 0) {
        mKind = (u8)(typ >> 6);
    } else {
        if (DistToCPlayer() >= FX32_CONST(200))
            return;
        {
            int sb = (unsigned int)RandomIntInternal(&gActorRng.value) % BTFLY_SWARM_SIZE;
            int sel;
            int i;
            int mask = typ & BTFLY_PARAM_GROUP_MASK;
            Vector3_16 rot = mPrevAngle;
            for (i = 1; i < BTFLY_SWARM_SIZE; i++) {
                if (i == sb)
                    sel = 1;
                else if (mask == BTFLY_GROUP_BOMB)
                    sel = BTFLY_KIND_BOMB;
                else
                    sel = BTFLY_KIND_PLAIN;
                rot.y += (s16)((unsigned int)RandomIntInternal(&gActorRng.value) >> 0x10);
                dActor_c::Spawn(ACTOR_BUTTERFLY, mask | (sel << 6), mPos, &rot, mAreaId, -1);
            }
            if (sb == 0)
                mKind = BTFLY_KIND_ONE_UP;
            else if (mask == BTFLY_GROUP_BOMB)
                mKind = BTFLY_KIND_BOMB;
            else
                mKind = BTFLY_KIND_PLAIN;
        }
    }

    mWanderAngle = (s16)((unsigned int)RandomIntInternal(&gActorRng.value) >> 0x10);
    mPrevAngle.y =
        (s16)(mWanderAngle +
              (int)(((unsigned int)RandomIntInternal(&gActorRng.value) >> 0x10) & 0x3fff)); /* a random angle within a quarter turn */
    mHorzSpeed =
        (int)(((unsigned int)RandomIntInternal(&gActorRng.value) >> 0x10) & 0xfff) * 0xf + /* 12 random bits times 15, plus 15 units: a speed of 15 to 30 units */
        FX32_CONST(15);
    mStateTimer = 0;
    mState = BTFLY_STATE_WANDER;
}

void daBtfly_c::State3()
{
    ApproachLinear(mPrevAngle.y, Vec3_HorzAngle(&mPos, &mHomePos), DEG(11.25));
    ApproachLinear(mPrevAngle.x, Vec3_VertAngle(&mPos, &mHomePos), DEG(0.44));
    UpdatePos(0);

    mPos.y -= FX_MUL(mHorzSpeed, FX_SinIdx((unsigned short)mPrevAngle.x >> 4)) +
              FX_CosIdx((unsigned short)(short)((mStateTimer << 16) / BTFLY_BOB_FRAMES) >> 4) * 20 / 4; /* 20 / 4: bob amplitude, 5 units */

    mStateTimer = mStateTimer + 1;
    if (mStateTimer > BTFLY_BOB_FRAMES)
        mStateTimer = 0;

    if (IsPlayerInRange(BTFLY_RETURN_RANGE))
        return;

    mPos.x = mHomePos.x;
    mPos.y = mHomePos.y;
    mPos.z = mHomePos.z;
    mState = BTFLY_STATE_WAIT;
}

void daBtfly_c::State2()
{
    daPly_c *player;
    Vector3 v;
    Vector3 d;

    mPos.x = mHomePos.x;
    mPos.y = mHomePos.y;
    mPos.z = mHomePos.z;

    player = ClosestPlayer();
    if (player != 0) {
        int *pp;
        Vec3_Sub(&d, &mPos, &player->mPos);
        v = d;
        if (Vec3_HorzLen(&v) > FX32_CONST(1200))
            mState = BTFLY_STATE_RETURN_HOME;

        pp = &player->mPos.x;
        mPos.x = mPrevPos.x;
        mPos.y = mPrevPos.y;
        mPos.z = mPrevPos.z;

        v.x = pp[0];
        v.y = pp[1];
        v.z = pp[2];
        v.x += mStateTimer * FX32_CONST(5) / 4;
        v.z += mStateTimer * FX32_CONST(5) / 4;
        ApproachLinear(mPrevAngle.y, Vec3_HorzAngle(&mPos, &v), DEG(4.22));

        pp = &player->mPos.x;
        v.x = pp[0];
        v.y = pp[1];
        v.z = pp[2];
        v.y += ((mStateTimer * 5 + 0x100) << 12) / 4; /* 64 units above the player, rising 1.25 units per frame */
        ApproachLinear(mPrevAngle.x, Vec3_VertAngle(&mPos, &v), DEG(7.03));

        UpdatePos(0);

        mPos.y -= (FX_MUL(mHorzSpeed, FX_SinIdx((unsigned short)mPrevAngle.x >> 4)) +
                   FX_CosIdx((unsigned short)(short)((mStateTimer << 16) / BTFLY_BOB_FRAMES) >> 4) * 20 / 4); /* 20 / 4: bob amplitude, 5 units */
        mStateTimer++;
        if (mStateTimer > BTFLY_BOB_FRAMES)
            mStateTimer = 0;
        return;
    }
    mPos.x = mPrevPos.x;
    mPos.y = mPrevPos.y;
    mPos.z = mPrevPos.z;
}

void daBtfly_c::State1()
{
    if (IsPlayerInRange(BTFLY_WAKE_RANGE) == 0)
        return;
    mState = BTFLY_STATE_FOLLOW_PLAYER;
    daPly_c *p = ClosestPlayer();
    mPrevAngle.y = Vec3_HorzAngle(&mPos, &p->mPos);
}

void daBtfly_c::State0()
{
    int n;
    int i;
    n = (param1 & BTFLY_PARAM_COUNT_MASK) - 1;
    Vector3_16 rot = mPrevAngle;
    for (i = 0; i < n; i++) {
        Vector3 pos;
        int r;
        r = RandomIntInternal(&gActorRng.value);
        pos.x = ((int)((unsigned int)r % 20) - 0xa) * FX32_CONST(10) + mPos.x; /* x offset: -10 to 9 times 10 units */
        r = RandomIntInternal(&gActorRng.value);
        pos.y = mPos.y + ((int)((unsigned int)r % 40) << 13); /* y offset: 0 to 39 times 2 units */
        r = RandomIntInternal(&gActorRng.value);
        pos.z = ((int)((unsigned int)r % 20) - 0xa) * FX32_CONST(10) + mPos.z; /* z offset: -10 to 9 times 10 units */
        r = RandomIntInternal(&gActorRng.value);
        rot.y += (r << 1) >> 16;
        dActor_c::Spawn(ACTOR_BUTTERFLY, 0, pos, &rot, mAreaId, -1);
    }
    mState = BTFLY_STATE_WAIT;
}

int daBtfly_c::CleanupResources()
{
    gButterflyModelFile.Release();
    gButterflyFlyAnimationFile.Release();
    gOneUpMushroomModelFile.Release();
    gIronBallModelFile.Release();
    return 1;
}

void daBtfly_c::OnPendingDestroy()
{
}

int daBtfly_c::Render()
{
    if (mState == BTFLY_STATE_RELEASE)
        return 1;
    if (mUseAnimModel != 0)
        mAnmModel.Render(0);
    else
        mModel.Render(&this->dActor_c::mScale);
    return 1;
}

int daBtfly_c::Behavior()
{
    (this->*sBtflyStates[mState])();

    if (mKind != BTFLY_KIND_SWARM) {
        int spd = mScale;
        dActor_c::mScale.x = spd;
        dActor_c::mScale.y = spd;
        dActor_c::mScale.z = spd;

        {
            int s = mHorzSpeed;
            int pitch = (unsigned short)mPrevAngle.x >> 4;
            mSpeed.y = FX_MUL(-FX_SinIdx(pitch), s);
            int horiz = FX_MUL(FX_CosIdx(pitch), s);
            int yaw = (unsigned short)mPrevAngle.y >> 4;
            mSpeed.x = FX_MUL(horiz, FX_SinIdx(yaw));
            /* The ROM recomputes the yaw index here; FX_CosIdx(yaw) is two
             * words short. */
            mSpeed.z = FX_MUL(horiz, FX_CosIdx((unsigned short)mPrevAngle.y >> 4));
        }
        UpdatePosWithOnlySpeed(0);
        mStateTimer++;
    }

    if (mState != BTFLY_STATE_RELEASE) {
        Vector3 t;
        Vec3_Asr(&t, &mPos, BTFLY_POS_SHIFT);
        Matrix4x3_FromTranslation(&gScratchMtx, t.x, t.y, t.z);
        mAngle.y = mPrevAngle.y;
        Matrix4x3_ApplyInPlaceToRotationY(&gScratchMtx, mAngle.y);
        if (mUseAnimModel != 0) {
            mAnmModel.mat4x3 = gScratchMtx;
            DropShadowRadHeight(mShadowModel1, mAnmModel.mat4x3, FX32_CONST(20), FX32_CONST(300), BTFLY_SHADOW_ALPHA);
            mAnmModel.Advance();
        } else {
            mModel.mat4x3 = gScratchMtx;
            DropShadowRadHeight(mShadowModel2, mModel.mat4x3, FX32_CONST(100), FX32_CONST(300), BTFLY_SHADOW_ALPHA);
        }
    }
    return 1;
}

int daBtfly_c::InitResources()
{
    dExtSimpleModel_c::LoadFile(gOneUpMushroomModelFile);
    dExtFrameCtrl_c::LoadFile(gButterflyFlyAnimationFile);
    dExtSimpleModel_c::LoadFile(gIronBallModelFile);
    BMD_File *bmd = dExtSimpleModel_c::LoadFile(gButterflyModelFile);

    if (mAnmModel.SetFile(bmd, 1, 1) == 0)
        return 0;
    mAnmModel.SetAnim((BCA_File *)gButterflyFlyAnimationFile.filePtr, ANIM_LOOP, FX32_ONE, 0);
    if (mShadowModel1.InitCylinder() == 0)
        return 0;
    if (mModel.SetFile((BMD_File *)gIronBallModelFile.filePtr, 1, 1) == 0)
        return 0;
    if (mShadowModel2.InitCylinder() == 0)
        return 0;

    mWithMeshClsn.Init(this, FX32_CONST(50), FX32_CONST(50), 0, 0);

    Vector3 v;
    v.x = 0;
    v.y = -FX32_CONST(50);
    v.z = 0;
    mdCcAcPos_c.Init(this, v, FX32_CONST(50), FX32_CONST(100), DCC_ENEMY, 0);

    int sub = (u8)(param1 & BTFLY_PARAM_GROUP_MASK);
    if (sub != BTFLY_GROUP_PLAIN && sub != BTFLY_GROUP_BOMB) {
        mKind = BTFLY_KIND_SWARM;
        mHorzSpeed = FX32_CONST(7.5);
        mStateTimer = ((u32)RandomIntInternal(&gActorRng.value) >> 16) % BTFLY_BOB_FRAMES;
        if ((u32)(u8)(param1 & BTFLY_PARAM_COUNT_MASK) > 1)
            mState = BTFLY_STATE_SPAWN_SWARM;
        else
            mState = BTFLY_STATE_WAIT;
    } else {
        mState = BTFLY_STATE_RELEASE;
    }

    mHomePos.x = mPos.x;
    mHomePos.y = mPos.y;
    mHomePos.z = mPos.z;

    int r = RandomIntInternal(&gActorRng.value);
    int fc = mAnmModel.GetFrameCount();
    u32 rem = (u32)r % (u32)fc;
    mAnmModel.currFrame = (rem << 16) >> 4;

    mScale = FX32_CONST(1.0);
    s32 spd = mScale;
    dActor_c::mScale.x = spd;
    dActor_c::mScale.y = spd;
    dActor_c::mScale.z = spd;
    mUseAnimModel = 1;
    return 1;
}

daBtfly_c *daBtfly_c_classInit() {
    return new daBtfly_c();
}

extern "C" SpawnInfo<daBtfly_c> g_profile_BUTTERFLY = {
    daBtfly_c_classInit, 0x0150, 0x0150, 0x00010002, 0x00032000, 0x00032000, 0x01000000, 0x00320000,
};

/* Static-init globals (was the handwritten __sinit_ov100_021473bc shard).
 * Definition order is the retail initializer's construction order: the model
 * handle, then the animation handle, then the state table. */
ModelFile gButterflyModelFile(ASSET_BUTTERFLY_BMD);
AnimFile gButterflyFlyAnimationFile(ASSET_BUTTERFLY_FLY_BCA);

ButterflyState sBtflyStates[8] = {
    &daBtfly_c::State0,
    &daBtfly_c::State1,
    &daBtfly_c::State2,
    &daBtfly_c::State3,
    &daBtfly_c::State4,
    &daBtfly_c::State5,
    &daBtfly_c::State6,
    &daBtfly_c::State7,
};
