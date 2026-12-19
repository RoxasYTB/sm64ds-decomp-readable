#define WBM_VARIANT_DROPPER 0
#define WBM_VARIANT_BOMB 1
#define WBM_VARIANT_FRAGMENT 2
#define WBM_VARIANT_RISING 3
#define WBM_STATE_DROP 0
#define WBM_STATE_FALL 1
#define WBM_STATE_BOUNCE 2
#define WBM_VARIANT_MASK 0xf
#define WBM_POLYGON_ID 0x16
#define WBM_DROP_HEIGHT FX32_CONST(1152)
#define WBM_LEAD_UNITS_PER_SPEED 0x1c
#define WBM_LEAD_BASE 0x64
#define WBM_DROP_COOLDOWN_FRAMES 150
#define WBM_NUM_BOUNCES 3
#define WBM_SQUASH_BURST FX32_CONST(0.0625)
#define WBM_SQUASH_BOUNCE FX32_CONST(0.1875)
#define WBM_SQUASH_DAMPING FX32_CONST(0.6875)
#define WBM_STRETCH_GROWTH FX32_CONST(1.25)
#define WBM_BOUNCE_BASE_SPEED FX32_CONST(48)
#define WBM_NUM_FRAGMENTS 5
#define WBM_SHADOW_RADIUS 0xa0
#define WBM_SHADOW_ALPHA 6

enum daWbm_c_AssetId {
    ASSET_WATER_BOMB_BMD = 0x042c
};

#include "game/game_common.h"
#include "engine/particle/particle_engine.h"
#include "engine/particle/particle_effect_ids.h"
#include "game/actors/enemy/water_bomb.h"
#include "engine/file/shared_file_ref.h"
#include "game/player/player_actor.h"
#include "nitro/fx/fx_types.h"
#include "game/actors/enemy/water_bomb_carry.h"
#include "nitro/fx/fx_trigonometry.h"
#include "audio/sound_player.h"
#include "engine/math/approach_helpers.h"
#include "engine/math/matrix_stack.h"
#include "engine/math/calc.h"
#include "nitro/fx/fx_coprocessor.h"
#include "audio/sound_ids.h"

typedef void (daWbm_c::*State)();

enum { ACTOR_PLAYER = 191, ACTOR_BOMBHEI = 206, ACTOR_WATERBOMB = 208 };

extern const WbmCarryOffset sWbmCarryOffsets[4] = {
    {0x00028000, 0x00000000, 0x0002d000},
    {0x00028000, 0x00000000, 0x00046000},
    {0x00030000, 0x00010000, 0x00000000},
    {0x00030000, 0x00000000, 0x0003c000},
};

extern "C" {
extern ModelFile gAbukuModelFile;
extern const u16 sBurstFragmentAngles[6] = {0x0000, 0x3000, 0x6000, 0x9000, 0xc000, 0x0000};
}

ModelFile gWaterBombModelFile(ASSET_WATER_BOMB_BMD);

extern State sWbmStateDropPmf;
extern State sWbmStateFallPmf;
extern State sWbmStateBouncePmf;

State sWbmStates[3] = {
    sWbmStateDropPmf,
    sWbmStateFallPmf,
    sWbmStateBouncePmf,
};

int *daWbm_c_classInit(void) {
    return (int *)new daWbm_c;
}

int daWbm_c::InitResources()
{
    BMD_File *bmd;

    mVariant = param1 & WBM_VARIANT_MASK;

    if (mVariant == WBM_VARIANT_FRAGMENT)
    {
        bmd = dExtSimpleModel_c::LoadFile(gAbukuModelFile);
        if (mModel.SetFile(bmd, 1, WBM_POLYGON_ID) == 0)
            return 0;
    }
    else
    {
        dExtSimpleModel_c::LoadFile(gAbukuModelFile);
        bmd = dExtSimpleModel_c::LoadFile(gWaterBombModelFile);
        if (mModel.SetFile(bmd, 1, WBM_POLYGON_ID) == 0)
            return 0;
    }

    if (mShadowModel.InitCylinder() == 0)
        return 0;

    if (mVariant == WBM_VARIANT_DROPPER)
        mState = WBM_STATE_DROP;
    else
        mState = WBM_STATE_FALL;

    if (mVariant != WBM_VARIANT_DROPPER)
    {
        if (mVariant == WBM_VARIANT_FRAGMENT)
        {
            mScale.x = FX32_CONST(0.5);
            mScale.y = FX32_CONST(0.5);
            mScale.z = FX32_CONST(0.5);
            mdCcAc_c.Init(this, FX32_CONST(20), FX32_CONST(40), DCC_CHAR_PROJECTILE | DCC_ENEMY, 0);
            mWithMeshClsn.Init(this, FX32_CONST(30), FX32_CONST(30), 0, 0);
        }
        else
        {
            mScale.x = FX32_ONE;
            mScale.y = FX32_ONE;
            mScale.z = FX32_ONE;
            mdCcAc_c.Init(this, FX32_CONST(40), FX32_CONST(80), DCC_CHAR_PROJECTILE | DCC_EXPLOSION | DCC_ENEMY, 0);
            mWithMeshClsn.Init(this, FX32_CONST(50), FX32_CONST(50), 0, 0);
        }
    }

    mStateTimer = 0;
    mBounceCount = 0;
    mUnusedValue = 0;
    mSpawnPos.x = mPos.x;
    mSpawnPos.y = mPos.y;
    mSpawnPos.z = mPos.z;

    if ((unsigned int)(mVariant - WBM_VARIANT_BOMB) <= 1)
    {
        mVertAccel = -FX32_CONST(3);
        mTerminalVelocity = -FX32_CONST(80);
    }

    return 1;
}

int daWbm_c::Behavior()
{
    if (CheckBurstHit()) {
        UpdateModelAndShadow();
        mdCcAc_c.Clear();
        return 1;
    }

    (this->*sWbmStates[mState])();

    if (mVariant != WBM_VARIANT_DROPPER) {
        UpdatePos(&mdCcAc_c);
        UpdateWMClsn(mWithMeshClsn, 0);
        if (mWithMeshClsn.IsOnWall()) {
            if (mVariant == WBM_VARIANT_BOMB)
                Burst();
            else
                MarkForDestruction();
            return 0;
        }
        UpdateModelAndShadow();
        mdCcAc_c.Clear();
        mdCcAc_c.Update();
    } else {
        DecIfAbove0_Short(&mStateTimer);
    }
    return 1;
}

int daWbm_c::Render()
{
    if (mVariant != WBM_VARIANT_DROPPER) {
        mModel.Render(&mScale);
    }
    return 1;
}

int daWbm_c::CleanupResources()
{
    if (mVariant == WBM_VARIANT_FRAGMENT) {
        gAbukuModelFile.Release();
    } else {
        gAbukuModelFile.Release();
        gWaterBombModelFile.Release();
    }
    return 1;
}

void daWbm_c::StateFall()
{
    if (mVariant != WBM_VARIANT_RISING) {
        if (mWithMeshClsn.IsOnGround() == 0)
            return;
        if (mVariant == WBM_VARIANT_BOMB) {
            mState = WBM_STATE_BOUNCE;
            Land();
            StateBounce();
            return;
        }
        MarkForDestruction();
        return;
    }
    if (mPos.y < FX32_CONST(6144))
        return;
    MarkForDestruction();
}

void daWbm_c::StateDrop()
{
    Vector3 spawnPos;
    daPly_c *player;
    s32 angle;
    s32 speed;
    u32 uangle;
    int lead;
    int angleIdx;
    s16 sine, cosine;
    int x, y, z;
    int playerY, bombY;

    if (mStateTimer != 0)
        return;
    player = ClosestPlayer();
    if (player == 0)
        return;
    {
        const Vector3 &pos = player->mPos;
        spawnPos.x = pos.x;
        spawnPos.y = pos.y;
        spawnPos.z = pos.z;
    }
    if (Vec3_HorzDist(&spawnPos, &mPos) > FX32_CONST(1500))
        return;
    playerY = spawnPos.y;
    bombY = mPos.y;
    if (playerY > bombY)
        return;

    angle = player->mPrevAngle.y;
    speed = player->mHorzSpeed;
    y = playerY + WBM_DROP_HEIGHT;
    uangle = (u32)(angle << 16) >> 16;
    angleIdx = (int)uangle >> 4;
    lead = speed >> 12;
    lead = lead * WBM_LEAD_UNITS_PER_SPEED;
    sine = FX_SinIdx(angleIdx);
    cosine = FX_CosIdx(angleIdx);
    lead = lead + WBM_LEAD_BASE;
    x = lead * sine + spawnPos.x;
    spawnPos.y = y;
    spawnPos.x = x;
    z = lead * cosine + spawnPos.z;
    spawnPos.z = z;
    dActor_c::Spawn(ACTOR_WATERBOMB, WBM_VARIANT_BOMB, spawnPos, 0, mAreaId, -1)->mHorzSpeed = 0;
    mStateTimer = WBM_DROP_COOLDOWN_FRAMES;
    PlayBank3SoundAt(NCS_SE_SCT_WAT_FALL, &mCamSpacePos);
}

void daWbm_c::StateBounce()
{
    int state = mBouncePhase;
    if (state == 0) {
        if (mBounceCount >= WBM_NUM_BOUNCES) {
            if (ApproachLinear(mSquashScale, WBM_SQUASH_BURST, mSquashSpeed) != 0) {
                Burst();
                return;
            }
        } else {
            if (ApproachLinear(mSquashScale, WBM_SQUASH_BOUNCE, mSquashSpeed) != 0)
                mBouncePhase++;
        }
        mSquashSpeed = FX_Div(FX_MUL(mSquashSpeed, WBM_SQUASH_DAMPING), FX32_ONE);
        mScale.y = mSquashScale;
        mScale.z = FX32_CONST(2) - mScale.y;
        mScale.x = mScale.z;
    } else if (state == 1) {
        int approach = ApproachLinear(mSquashScale, FX32_ONE, mSquashSpeed);
        if (approach != 0) {
            daPly_c *player;
            mBouncePhase++;
            mSpeed.y = (mBounceCount << 13) + WBM_BOUNCE_BASE_SPEED;
            mHorzSpeed = FX32_CONST(6);
            player = ClosestPlayer();
            if (player != 0) {
                mPrevAngle.y = Vec3_HorzAngle(&mPos, &player->mPos);
            } else {
                Burst();
                return;
            }
        }
        mSquashSpeed = FX_Div(FX_MUL(mSquashSpeed, WBM_STRETCH_GROWTH), FX32_ONE);
        mScale.y = mSquashScale;
        mScale.z = FX32_CONST(2) - mScale.y;
        mScale.x = mScale.z;
    } else {
        if (mSpeed.y >= 0) {
            mScale.x = FX32_CONST(0.9375);
            mScale.y = FX32_CONST(1.125);
            mScale.z = FX32_CONST(0.9375);
        } else {
            mState = WBM_STATE_FALL;
            mScale.x = FX32_ONE;
            mScale.y = FX32_ONE;
            mScale.z = FX32_ONE;
        }
    }
}

int daWbm_c::CheckBurstHit()
{
    Vector3 pos;
    u32 otherID = mdCcAc_c.otherOwner;
    if (otherID != 0) {
        daPly_c *other = static_cast<daPly_c *>(dActor_c::FindWithID(otherID));
        if (other != 0) {
            u16 actorID = other->actorID;

            int cmp = actorID == ACTOR_PLAYER;
            if (cmp) {
                pos.x = mPos.x;
                pos.y = mPos.y;
                pos.z = mPos.z;
                other->Hurt(pos, 1, FX32_CONST(12), 1, 0, 1);
                if (mVariant == WBM_VARIANT_BOMB) {
                    Particle::System::NewSimple(kPtclWaterBombBurstA, mPos.x, mPos.y, mPos.z);
                    Particle::System::NewSimple(kPtclWaterBombBurstB, mPos.x, mPos.y, mPos.z);
                    Burst();
                    return 1;
                }
            } else {
                cmp = actorID == ACTOR_BOMBHEI;
                if (cmp) {
                    if (mVariant == WBM_VARIANT_BOMB) {
                        Burst();
                        return 1;
                    }
                }
            }
        }
    }
    return 0;
}

void daWbm_c::Burst()
{
    int i;
    for (i = 0; i < WBM_NUM_FRAGMENTS; i++) {
        dActor_c *frag =
            dActor_c::Spawn(ACTOR_WATERBOMB, WBM_VARIANT_FRAGMENT, mPos, (const Vector3_16 *)0, mAreaId, -1);
        frag->mSpeed.x = 0;
        frag->mSpeed.y = FX32_CONST(20);
        frag->mSpeed.z = 0;
        frag->mHorzSpeed = FX32_CONST(20);
        frag->mPrevAngle.x = 0;
        frag->mPrevAngle.y = sBurstFragmentAngles[i];
        frag->mPrevAngle.z = 0;
    }
    PlayBank3SoundAt(NCS_SE_SCT_WAT_SPLASH, &mCamSpacePos);
    MarkForDestruction();
}

void daWbm_c::UpdateModelAndShadow() {
    Vector3 shadowPos;
    Vec3_Asr(&shadowPos, &mPos, 3);
    Matrix4x3_FromTranslation(&gScratchMtx, shadowPos.x, shadowPos.y, shadowPos.z);
    mShadowMat = gScratchMtx;
    Matrix4x3_ApplyInPlaceToRotationY(&gScratchMtx, mAngle.y);
    mModel.mat4x3 = gScratchMtx;
    DropShadowRadHeight(mShadowModel, mShadowMat, mScale.x * WBM_SHADOW_RADIUS, FX32_CONST(1000), WBM_SHADOW_ALPHA);
}

void daWbm_c::Land()
{
    mSquashSpeed = FX32_CONST(0.375);
    mSquashScale = mScale.y;
    mBounceCount++;
    mUnusedValue = 0;
    mSpeed.y = 0;
    mHorzSpeed = 0;
    mBouncePhase = 0;
    PlayBank3SoundAt(NCS_SE_SCT_WAT_BOUND, &mCamSpacePos);
}

u8 sWbmBssTail[0x18];
