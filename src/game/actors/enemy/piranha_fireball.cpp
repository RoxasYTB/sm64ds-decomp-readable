#pragma defer_codegen off

#include "game/game_common.h"
#include "game/actor/spawn_params.h"
#include "game/player/player_actor.h"
#include "engine/save/save_file.h"
#include "audio/sound_player.h"
#include "game/actors/enemy/piranha_fireball.h"
#include "game/actors/boss/bowser.h"
#include "engine/collision/terrain_query_actor.h"
#include "engine/math/approach_helpers.h"
#include "engine/math/calc.h"
#include "engine/math/matrix_stack.h"
#include "engine/particle/particle_engine.h"
#include "engine/particle/particle_effect_ids.h"
#include "nitro/fx/fx_types.h"
#include "engine/math/course_random.h"
#include "nitro/fx/fx_trigonometry.h"
#include "audio/sound_ids.h"
#include "game/actor/enemy_defeat_ids.h"

enum {
    ACTOR_FPAKUN_BALL = 254,
    ACTOR_KOOPA = 279,
    ACTOR_OBJ_MARIO_CAP = 269,
    ACTOR_COIN = 288,
    ACTOR_PLAYER = 191
};

enum { MFLAG_YOSHI_MOUTH_A = 0x20000, MFLAG_YOSHI_MOUTH_B = 0x40000 };

enum { VARIANT_DROPS_ITEM = 0, VARIANT_KEEPS_HEADING = 3, VARIANT_COIN_DROP = 4 };

enum { HIT_MEGA_CHARACTER = 0x10 };

#define FPKN_DROP_ROLLS 10
#define FPKN_DROP_THRESHOLD 4
#define FPKN_NUM_CAP_CHARS 3
#define FPKN_CAP_SPAWN_KIND 0xb
#define FPKN_POS_SHIFT 3
#define FPKN_SHADOW_ALPHA 0xf
#define FPKN_KILL_MODE 2
#define FPKN_KILL_RESULT_HIT 2
#define FPKN_BALL_CLEAR_FLAGS 0x10000001
#define FPKN_DEATH_FRAMES 30
#define FPKN_ACCEL_STEP 0x999
#define FPKN_TURN_STEP 0x200
#define FPKN_VARIANT_MASK 7

const s32 sTrailParticleByVariant[5] = {0xa0, 0x105, 0x7f, 0xa0, 0xaf};
const s32 sTrailHeightByVariant[5] = {0x78000, 0x46000, 0x82000, 0x78000, 0x6e000};
const s32 sSparkParticleByVariant[5] = {0xa1, 0x106, 0x80, 0xa1, 0xb0};

void PlayBank3SoundAtPosition(unsigned int, const Vector3 *);

daFPknBall_c::~daFPknBall_c() {}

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
                    unlocked = (unlocked | (1 << c)) & 0xff;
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

daFPknBall_c *daFPknBall_c_classInit() {
    return new daFPknBall_c();
}

extern "C" SpawnInfo<daFPknBall_c> g_profile_FPAKUN_BALL = {
    daFPknBall_c_classInit,
    0x00fe,
    0x0070,
    0x00000002,
    0x00050000,
    0x00050000,
    0x01000000,
    0x00500000,
};
