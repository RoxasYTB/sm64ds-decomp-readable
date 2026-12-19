//cpp
/* daFPknBall_c (FPAKUN_BALL, actor 254): the fireball the fire piranha plant
 * spits. daFPkn_c hands it to dActor_c::SpawnFireball with param1 = 3. It
 * flies along its heading until it has covered mMaxDistance (1500 units),
 * burns a daPly_c it touches, and is knocked away when its collider reports
 * hitFlags bit 0x10 (mega character, by dCc_c.h's unverified table).
 * On expiry, a wall or water it puffs into dust and destroys itself.
 * 10 functions in ov002; the last is the registry factory
 * daFPknBall_c_classInit, `new daFPknBall_c()`.
 *
 * RTTI names daFPknBall_c. One out-of-line destructor under defer_codegen
 * off emits D1, D0, then a homeless D2, and .text follows source order.
 */
// What stays, and why:
// - Vec3_Asr, PlayBank3SoundAtPosition and UpdateKillByWallOrGround have no shared header,
//   so they keep a local extern "C" block.
// - Behavior tests the two Yoshi-mouth flags and the hitter's actor ID
//   through int flag locals. Tested inline, the branches change shape.
// - TryDropItem writes a byte at +0x42b on actor 279 so a second
//   cap is not dropped. Nothing here names that field.

#pragma defer_codegen off

#include "common.h"
#include "SpawnInfo.h"
#include "daPly_c.h"
#include "SaveData.h"
#include "Sound.h"
#include "daFPknBall_c.h"
#include "daKpa_c.h"
#include "dBgCh_Actr.h"
#include "math/Approach.h"
#include "math/CalcLib.h"
#include "math/MtxStack.h"
#include "Particle__System.h"
#include "ParticleIds.h"
#include "nitro/fx/fx.h"
#include "LevelRng.h"
#include "nitro/fx/fx_trig.h"
#include "sound_data.h"
#include "enemy_death_ids.h"

/* Actor IDs, from symbols/actor_debug_names.tsv. */
enum {
    ACTOR_FPAKUN_BALL = 254,
    ACTOR_KOOPA = 279,
    ACTOR_OBJ_MARIO_CAP = 269,
    ACTOR_COIN = 288,
    ACTOR_PLAYER = 191
};

/* dActor_c::mFlags bits the framework leaves to actor code. */
enum { MFLAG_YOSHI_MOUTH_A = 0x20000, MFLAG_YOSHI_MOUTH_B = 0x40000 };

/* The ball's param1 & 7, named for what Behavior does with it. Variant 3 is
 * what daFPkn_c spawns; other values are not distinguished here. */
enum { VARIANT_DROPS_ITEM = 0, VARIANT_KEEPS_HEADING = 3, VARIANT_COIN_DROP = 4 };

/* dCc_c::hitFlags bit, per the table in dCc_c.h. */
enum { HIT_MEGA_CHARACTER = 0x10 };

#define FPKN_DROP_ROLLS 10 /* a random 0..9 */
#define FPKN_DROP_THRESHOLD 4 /* rolls of 4 or more drop nothing here */
#define FPKN_NUM_CAP_CHARS 3 /* every character before SAVE_CHAR_YOSHI, who has no cap */
#define FPKN_CAP_SPAWN_KIND 0xb /* low byte of the cap's spawnParam, the character is in the byte above */
#define FPKN_POS_SHIFT 3
#define FPKN_SHADOW_ALPHA 0xf
#define FPKN_KILL_MODE 2 /* last argument of UpdateKillByWallOrGround */
#define FPKN_KILL_RESULT_HIT 2 /* the result value that triggers the dust below */
#define FPKN_BALL_CLEAR_FLAGS 0x10000001 /* profile bit 0x10000000 and MFLAG bit 0 (clip behavior), consumer unrecovered */
#define FPKN_DEATH_FRAMES 30
#define FPKN_ACCEL_STEP 0x999
#define FPKN_TURN_STEP 0x200
#define FPKN_VARIANT_MASK 7

/* Per-variant trail height and the two particle ids. mVariant is param1 & 7;
   the retail tables hold the five values the fireball actually indexes. */
const s32 sTrailParticleByVariant[5] = {0xa0, 0x105, 0x7f, 0xa0, 0xaf};
const s32 sTrailHeightByVariant[5] = {0x78000, 0x46000, 0x82000, 0x78000, 0x6e000};
const s32 sSparkParticleByVariant[5] = {0xa1, 0x106, 0x80, 0xa1, 0xb0};

/* local extern: arm9/ov002 C helpers with no shared header yet. Vec3_Asr is
   not among them any more -- math/CalcLib.h, included above, declares it. */
void PlayBank3SoundAtPosition(unsigned int, const Vector3 *);

/* D1: own vptr, then the members in reverse declaration order (dExtShadowModel_c,
 * dBgCh_Actr, dCcAc_c), then dEnemyBase_c's destructor. D0 is the same body
 * plus the inherited operator delete; it has no source of its own. */
daFPknBall_c::~daFPknBall_c() {}

/* Roll 0..9; on 0..3 spawn a coin (actor 288) at the ball's position and zero
 * its velocity words. Called when a variant-4 ball ends by range or water. */
void daFPknBall_c::TryDropCoin() {
    dActor_c *coin;
    if (((unsigned int)RandomIntInternal(&gActorRng.value) >> 0x10) % FPKN_DROP_ROLLS >= FPKN_DROP_THRESHOLD)
        return;
    coin = dActor_c::Spawn(ACTOR_COIN, 0, mPos, 0, mAreaId, -1);
    if (coin != 0) {
        coin->mSpeed.x = 0;
        coin->mSpeed.y = 0;
        coin->mSpeed.z = 0;
    }
}

/* Death drop of a variant-0 ball. Rolls 0..9. On 4..9, gives up if any
 * FPAKUN_BALL already exists. Otherwise, if the closest player's param1 is 3
 * and the actor 279 has not yet handed one out, spawns a cap (actor 269) for a
 * random unlocked character 0..2 and sets Bowser's mCapActorAlive. If none
 * of that happens, a roll below 4 spawns a coin as TryDropCoin does. */
void daFPknBall_c::TryDropItem() {
    u8 roll = (((u32)RandomIntInternal(&gActorRng.value) >> 0x10) % FPKN_DROP_ROLLS);
    if (roll >= FPKN_DROP_THRESHOLD) {
        if (ClosestWithActorID(ACTOR_FPAKUN_BALL) != 0)
            return;
    }
    {
        daPly_c *player = ClosestPlayer();
        daKpa_c *koopa;
        if (player != 0 && player->param1 == PLAYER_CHAR_YOSHI &&
            (koopa = (daKpa_c *)dActor_c::FindWithActorID(ACTOR_KOOPA, 0)) != 0 &&
            koopa->mCapActorAlive == 0) {
            int c;
            int idx;
            int unlocked = 0;
            for (c = 0; c < FPKN_NUM_CAP_CHARS; c++) {
                if (SaveData::IsCharacterUnlocked(c) != 0) {
                    unlocked = (unlocked | (1 << c)) & 0xff; /* keeps the byte */
                }
            }
            do {
                idx = ((u32)RandomIntInternal(&gActorRng.value) >> 0x10) % FPKN_NUM_CAP_CHARS;
            } while ((unlocked & (1 << idx)) == 0);
            if (dActor_c::Spawn(ACTOR_OBJ_MARIO_CAP, (idx << 8) | FPKN_CAP_SPAWN_KIND, mPos, &mAngle, mAreaId,
                                -1) != 0) {
                koopa->mCapActorAlive = 1;
                return;
            }
        }
    }
    if (roll >= FPKN_DROP_THRESHOLD)
        return;
    {
        dActor_c *coin = dActor_c::Spawn(ACTOR_COIN, 0, mPos, 0, mAreaId, -1);
        if (coin != 0) {
            coin->mSpeed.x = 0;
            coin->mSpeed.y = 0;
            coin->mSpeed.z = 0;
        }
    }
}

/* Per-frame visuals: refresh the two trail particles at the ball's position
 * (x mirrored when mMirrored is set), move the shadow matrix to that
 * position >> 3, and draw the drop shadow. */
void daFPknBall_c::UpdateVisuals() {
    Vector3 pos;
    Vector3 shadowPos;

    pos = mPos;
    if (mMirrored != 0)
        pos.x *= -1;
    pos.y += sTrailHeightByVariant[mVariant];

    mTrailEffect = Particle::System::NewCleanParticle(mTrailEffect, sTrailParticleByVariant[mVariant],
                                                      pos.x, pos.y, pos.z, 0);

    mSparkEffect = (void *)Particle::System::New((u32)mSparkEffect, sSparkParticleByVariant[mVariant],
                                                 pos.x, pos.y, pos.z, 0, 0);

    pos = mPos;
    if (mMirrored != 0)
        pos.x *= -1;
    Vec3_Asr(&shadowPos, &pos, FPKN_POS_SHIFT);
    Matrix4x3_FromTranslation(&gScratchMtx, shadowPos.x, shadowPos.y, shadowPos.z);
    mShadowMat = gScratchMtx;
    DropShadowRadHeight(mShadowModel, mShadowMat, FX32_CONST(40), FX32_CONST(100), FPKN_SHADOW_ALPHA);
}

int daFPknBall_c::Render() {
    return 1;
}

/* _ZN12daFPknBall_c8BehaviorEv at daFPknBall_c::Behavior.
 *
 * Order of business: with the first Yoshi-mouth flag set only the visuals run;
 * with the second nothing runs. Then the clsn result: 2 puffs into dust, any
 * other non-zero result just refreshes the visuals. Then aim (at the closest
 * player unless the variant is 3), handle whatever hit the collider, steer,
 * move, and die on range, wall or water.
 *
 * Each dust puff copies its position once more before the call (dustArgN):
 * passing dustPosN straight to DisappearPoofDustAt is 0x3c bytes short.
 */
int daFPknBall_c::Behavior() {
    Vector3 dustPos1;
    Vector3 sparkPos;
    Vector3 dustPos2, dustPos3, dustArg1, dustArg2, dustArg3;
    int flags;
    int clsnResult;
    void *hitActor;
    int flatSpeed;
    int hitByID;

    flags = mFlags;
    {
        int b = (flags & MFLAG_YOSHI_MOUTH_A) != 0;
        if (b) {
            UpdateVisuals();
            return 1;
        }
    }
    {
        int b = (flags & MFLAG_YOSHI_MOUTH_B) != 0;
        if (b)
            return 1;
    }

    clsnResult = this->UpdateKillByWallOrGround(&mWithMeshClsn, 0, FPKN_KILL_MODE);
    if (clsnResult != 0) {
        if (clsnResult == FPKN_KILL_RESULT_HIT) {
            dustPos1 = mPos;
            if (mMirrored != 0)
                dustPos1.x *= -1;
            dustPos1.y += FX32_CONST(80);
            dustArg1 = dustPos1;
            DisappearPoofDustAt(dustArg1);
        } else {
            UpdateVisuals();
        }
        return 1;
    }

    mTargetPlayer = ClosestPlayer();
    if (mTargetPlayer != 0 && mVariant != VARIANT_KEEPS_HEADING) {
        mTargetAngleY = Vec3_HorzAngle(&mPos, &mTargetPlayer->mPos);
    } else {
        mTargetAngleY = mAngle.y;
    }

    hitByID = mdCcAc_c.otherOwner;
    if (hitByID != 0) {
        if ((mdCcAc_c.hitFlags & DCC_YOSHI_TONGUE) == 0) {
            hitActor = dActor_c::FindWithID(hitByID);
            if (hitActor != 0) {
                if (mdCcAc_c.hitFlags & HIT_MEGA_CHARACTER) {
                    /* Knocked away from the hitter: a short hop into death state 8. */
                    mFlags &= ~FPKN_BALL_CLEAR_FLAGS;
                    mPrevAngle.y = Vec3_HorzAngle(&((dActor_c *)hitActor)->mPos, &mPos);
                    mHorzSpeed = FX32_CONST(10);
                    mSpeed.y = FX32_CONST(40);
                    mDeathTimer = FPKN_DEATH_FRAMES;
                    mSpinRateX = 0;
                    mSpinRateY = 0;
                    mSpinRateZ = 0;
                    mDeathState = ENEMY_DEATH_INVINCIBLE_CHAR;
                    mVertAccel = -FX32_CONST(2);
                    mTerminalVelocity = -FX32_CONST(50);
                    Sound::PlayBank0(NCS_SE_PT_HIT_S, mCamSpacePos);
                    sparkPos = mPos;
                    sparkPos.y += OnAimedAtWithEgg();
                    Particle::System::NewSimple(kPtclKnockAwayA, sparkPos.x, sparkPos.y,
                                                sparkPos.z);
                    Particle::System::NewSimple(kPtclKnockAwayB, sparkPos.x, sparkPos.y,
                                                sparkPos.z);
                    UpdateVisuals();
                    mdCcAc_c.Clear();
                    return 1;
                }
                {
                    int hitPlayer = ((daPly_c *)hitActor)->actorID == ACTOR_PLAYER;
                    if (hitPlayer && ((daPly_c *)hitActor)->mIsMetal == 0 &&
                        ((daPly_c *)hitActor)->mIsVanish == 0) {
                        ((daPly_c *)hitActor)->Burn();
                        {
                            dustPos2 = mPos;
                            if (mMirrored != 0)
                                dustPos2.x *= -1;
                            dustPos2.y += FX32_CONST(80);
                            dustArg2 = dustPos2;
                            DisappearPoofDustAt(dustArg2);
                        }
                        if (mVariant == VARIANT_COIN_DROP)
                            PlayBank3SoundAtPosition(NCS_SE_SCT_KTL_FIRE_GO_OUT, &mCamSpacePos);
                        MarkForDestruction();
                    }
                }
            }
        } else {
            mdCcAc_c.flags |= DCC_DISABLED;
        }
    }

    dBgCh_Actr_UpdateContinuous_Veneer(&mWithMeshClsn);
    if (ApproachLinear(mHorzSpeed, mTargetSpeed, FPKN_ACCEL_STEP) != 0) {
        ApproachLinear(mPrevAngle.y, mTargetAngleY, FPKN_TURN_STEP);
    }

    /* mPrevAngle.y is the heading (ApproachLinear steers it toward
     * mTargetAngleY) and mPrevAngle.x the pitch; FX_SinCosTable_ holds (sin, cos)
     * pairs in fix12. */
    flatSpeed = (mHorzSpeed * FX_CosIdx((u16)mPrevAngle.x >> 4)) / 0x1000;
    mSpeed.x = (flatSpeed * FX_SinIdx((u16)mPrevAngle.y >> 4)) / 0x1000;
    mSpeed.y = (-mHorzSpeed * FX_SinIdx((u16)mPrevAngle.x >> 4)) / 0x1000;
    mSpeed.z = (flatSpeed * FX_CosIdx((u16)mPrevAngle.y >> 4)) / 0x1000;
    mPos.x += mSpeed.x;
    mPos.y += mSpeed.y;
    mPos.z += mSpeed.z;

    mdCcAc_c.Clear();
    mdCcAc_c.Update();
    mDistanceFlown += mHorzSpeed;

    if (mDistanceFlown > mMaxDistance || mWithMeshClsn.IsOnWall() != 0 ||
        mWithMeshClsn.TouchesWater() != 0) {
        u8 variant = mVariant;
        if (variant == VARIANT_DROPS_ITEM) {
            TryDropItem();
        } else if (variant == VARIANT_COIN_DROP && mWithMeshClsn.IsOnWall() == 0) {
            TryDropCoin();
        }
        {
            dustPos3 = mPos;
            if (mMirrored != 0)
                dustPos3.x *= -1;
            dustPos3.y += FX32_CONST(80);
            dustArg3 = dustPos3;
            DisappearPoofDustAt(dustArg3);
        }
        if (mVariant == VARIANT_COIN_DROP)
            PlayBank3SoundAtPosition(NCS_SE_SCT_KTL_FIRE_GO_OUT, &mCamSpacePos);
        MarkForDestruction();
    }

    mStateTimer += 1;
    UpdateVisuals();
    return 1;
}

int daFPknBall_c::InitResources() {
    if (mShadowModel.InitCylinder() == 0)
        return 0;
    mdCcAc_c.Init(this, FX32_CONST(40), FX32_CONST(80), DCC_CHAR_MOVEMENT | DCC_ENEMY, 0);
    mWithMeshClsn.Init(this, FX32_CONST(50), FX32_CONST(50), 0, 0);
    mWithMeshClsn.StartDetectingWater();
    mStateTimer = 0;
    mUnusedAngle = 0;
    mDistanceFlown = 0;
    mMaxDistance = FX32_CONST(1500);
    mVariant = param1 & FPKN_VARIANT_MASK;
    mTrailEffect = 0;
    mSparkEffect = 0;
    {
        unsigned char v = mVariant;
        if (v != VARIANT_DROPS_ITEM && v != VARIANT_COIN_DROP) {
            mdCcAc_c.vulnFlags |= DCC_YOSHI_TONGUE;
        }
    }
    return 1;
}

s32 daFPknBall_c::OnYoshiTryEat() {
    unsigned char b = mVariant;
    if (b != VARIANT_DROPS_ITEM && b != VARIANT_COIN_DROP)
        return YOSHI_EAT_FIRE;
    return YOSHI_EAT_NONE;
}

/* FPAKUN_BALL registry factory. */
daFPknBall_c *daFPknBall_c_classInit() {
    return new daFPknBall_c();
}

extern "C" SpawnInfo<daFPknBall_c> g_profile_FPAKUN_BALL = {
    daFPknBall_c_classInit,
    0x00fe,     /* behavior priority */
    0x0070,     /* render priority */
    0x00000002, /* actorFlags */
    0x00050000,
    0x00050000,
    0x01000000,
    0x00500000,
};
