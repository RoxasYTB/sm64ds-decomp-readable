enum daTor_c_AssetId {
    ASSET_SAND_TORNADO_BCA = 0x041c,
    ASSET_SAND_TORNADO_BMD = 0x041d
};

#pragma defer_codegen off

#include "game/game_decls.h"
#include "game/actors/enemy/tornado.h"
#include "game/player/player_actor.h"
#include "engine/file/shared_file_ref.h"
#include "audio/sound_player.h"
#include "engine/collision/surface_attributes.h"
#include "nitro/fx/fx_types.h"
#include "nitro/fx/fx_trigonometry.h"
#include "engine/math/approach_helpers.h"
#include "engine/math/calc.h"
#include "engine/math/matrix_stack.h"
#include "engine/particle/particle_engine.h"
#include "engine/particle/particle_effect_ids.h"
#include "msl/msl_core.h"
#include "audio/sound_ids.h"

#define TOR_SAND_TORNADO_POLYGON_ID 0x15

#define TOR_STATE2_STATE_TIMER_FRAMES_LIMIT 360
#define TOR_STATE1_CHASE_TIMER_FRAMES_LIMIT 900
#define TOR_STATE0_CHASE_TIMER_FRAMES_LIMIT 900
#define TOR_STATE0_STATE_TIMER_FRAMES_LIMIT 60
#define TOR_SPIN_FRAME_SCALE 0x666
#define TOR_SPIN_RADIUS_GAIN 0x4cc
#define TOR_SPIN_HEIGHT_BASE 0x800
#define TOR_SPIN_YAW_STEP 0x2c00
#define TOR_CLSN_RADIUS_PER_SCALE 0x514
#define TOR_CLSN_HEIGHT_PER_SCALE 0xfa0
#define TOR_GROW_FRAMES 60
#define TOR_MATERIAL_POLYGON_ID 0x16
#define TOR_CHASE_RANGE_UNSET 0xff

#define ACTOR_ONIMASU 309

extern BTA_File sTorTexAnim;

ModelFile gSandTornadoModelFile(ASSET_SAND_TORNADO_BMD);
AnimFile gSandTornadoAnimationFile(ASSET_SAND_TORNADO_BCA);

daTor_c::~daTor_c()
{
}

void daTor_c::UpdateSpin(s32 scale)
{
    u16 idx = mSpinPhase;
    s16 wave = FX_CosIdx(idx >> 4);
    s32 radiusScale = (wave + FX32_ONE) >> 1;
    s32 frameScale = FX_MUL(scale, TOR_SPIN_FRAME_SCALE);
    s32 radius = FX_MUL(radiusScale, TOR_SPIN_RADIUS_GAIN);
    radius += FX32_CONST(1.0);
    mScale.x = FX_MUL(radius, frameScale);

    u16 idx2 = mSpinPhase;
    s16 wave2 = FX_CosIdx(idx2 >> 4);
    s32 heightScale = ((FX32_ONE - wave2) >> 2) + TOR_SPIN_HEIGHT_BASE;
    mScale.y = FX_MUL(heightScale, frameScale);

    mScale.z = mScale.x;
    mSpinPhase += DEG(2.8125);
    mHorzSpeed = FX32_CONST(14);
    mAngle.y += TOR_SPIN_YAW_STEP;
    mdCcAc_c.radius = mScale.x * TOR_CLSN_RADIUS_PER_SCALE;
    mdCcAc_c.height = mScale.y * TOR_CLSN_HEIGHT_PER_SCALE;
    mScale.x <<= 1;
    mScale.y <<= 2;
    mScale.z <<= 1;
}

#define TOR_STATE_WAIT 0
#define TOR_STATE_CHASE 1
#define TOR_STATE_VANISH 2

void daTor_c::State2()
{
    s32 scale = (TOR_GROW_FRAMES - mStateTimer) << 12;
    if (scale >= 0) {
        UpdateSpin(scale / TOR_GROW_FRAMES);
        return;
    }
    mdCcAc_c.flags |= DCC_DISABLED;
    mCaughtActor = 0;

    daPly_c *player = ClosestPlayer();
    if (player) {
        dActor_c *actor = (dActor_c *)player;
        if (Vec3_HorzDist(&mHomePos, &actor->mPos) > FX32_CONST(2500))
            mState = TOR_STATE_WAIT;
        if (mStateTimer > TOR_STATE2_STATE_TIMER_FRAMES_LIMIT)
            mState = TOR_STATE_WAIT;
        return;
    }
    mState = TOR_STATE_WAIT;
}

void daTor_c::State1()
{
    Vector3 playerPos;
    s16 angle;
    ++mChaseTimer;

    angle = Vec3_HorzAngle(&mPos, &mHomePos);
    mAngleToHome = angle;

    mSoundHandle = Sound::PlayLong(mSoundHandle, NCS_SEQARC_SCENE, NCS_SE_SCL_SANDSTORM, mCamSpacePos, 0);
    mHorzSpeed = FX32_CONST(20);

    daPly_c *player = ClosestPlayer();
    if (player != 0) {
        {
            s32 *pos = &((dActor_c *)player)->mPos.x;
            playerPos.x = pos[0];
            playerPos.y = pos[1];
            playerPos.z = pos[2];
        }

        if (Vec3_HorzDist(&mHomePos, &playerPos) < mChaseRange && mTriggerCount == 0 &&
            mChaseTimer < TOR_STATE1_CHASE_TIMER_FRAMES_LIMIT) {
            angle = Vec3_HorzAngle(&mPos, &playerPos);
            mAngleToPlayer = angle;
            ApproachLinear(mPrevAngle.y, mAngleToPlayer, DEG(2.8125));
            if (mCaughtActor != 0 && ((daPly_c *)mCaughtActor)->IsTornadoSpinning() != 0)
                ++mTriggerCount;
        } else {
            ApproachLinear(mPrevAngle.y, mAngleToHome, DEG(2.8125));
            if (Vec3_HorzDist(&mHomePos, &mPos) < FX32_CONST(200))
                mState = TOR_STATE_VANISH;
        }
    } else {
        mState = TOR_STATE_VANISH;
        return;
    }

    if (Vec3_Dist(&mPos, &playerPos) > FX32_CONST(3000) || mChaseTimer >= TOR_STATE1_CHASE_TIMER_FRAMES_LIMIT)
        mState = TOR_STATE_VANISH;

    UpdatePos(0);
    dBgCh_Actr_UpdateContinuous_Veneer(&mWithMeshClsn);
    if (mWithMeshClsn.IsOnWall() != 0) {
        Vector3 normal;
        dBgPi *wall = mWithMeshClsn.GetWallResult();
        wall->surface.CopyNormalTo(normal);
        mPrevAngle.y = cstd::atan2(normal.x, normal.z);
    }

    UpdateSpin(DEG(22.5));

    mParticleHandle0 =
        Particle::System::New(mParticleHandle0, kPtclTornadoA, mPos.x, mPos.y, mPos.z, 0, 0);
    mParticleHandle1 =
        Particle::System::New(mParticleHandle1, kPtclTornadoB, mPos.x, mPos.y, mPos.z, 0, 0);
}

void daTor_c::State0()
{
    if (mChaseTimer >= TOR_STATE0_CHASE_TIMER_FRAMES_LIMIT) {
        mPos.x = mHomePos.x;
        mPos.y = mHomePos.y;
        mPos.z = mHomePos.z;
    }

    if (mTriggerCount == 0) {
        mParticleHandle1 = 0;
        mParticleHandle0 = mParticleHandle1;
        mScale.x = 0;
        mScale.y = 0;
        mScale.z = 0;
        mUnusedTimer = 0;
        if (DistToCPlayer() < FX32_CONST(1500))
            ++mTriggerCount;
        mStateTimer = 0;
        mdCcAc_c.flags &= ~DCC_DISABLED;
        mChaseTimer = 0;
    } else {
        mSoundHandle = Sound::PlayLong(mSoundHandle, NCS_SEQARC_SCENE, NCS_SE_SCL_SANDSTORM, mCamSpacePos, 0);
        UpdateSpin((mStateTimer << 12) / TOR_GROW_FRAMES);
        if (mStateTimer >= TOR_STATE0_STATE_TIMER_FRAMES_LIMIT)
            mState = TOR_STATE_CHASE;
    }
}

int daTor_c::CleanupResources()
{
    gSandTornadoModelFile.Release();
    gSandTornadoAnimationFile.Release();
    return 1;
}

int daTor_c::Render()
{
    mTextureTransformer.Update(mAnmModel.data);
    mAnmModel.Render(&mScale);
    return 1;
}

int daTor_c::Behavior()
{
    int s = mState;
    switch (s) {
    case TOR_STATE_WAIT: State0(); break;
    case TOR_STATE_CHASE: State1(); break;
    case TOR_STATE_VANISH: State2(); break;
    }
    ++mStateTimer;
    if (s != mState) {
        mStateTimer = 0;
        mTriggerCount = 0;
    }
    unsigned int id = mdCcAc_c.otherOwner;
    if (id != 0 && (mdCcAc_c.hitFlags & DCC_PLAYER) != 0) {
        dActor_c *o = dActor_c::FindWithID(id);
        if (o != 0) {
            dActor_c *closest = ClosestWithActorID(ACTOR_ONIMASU );
            if (closest == 0 || Vec3_Dist(&o->mPos, &closest->mPos) > FX32_CONST(280)) {
                if (((daPly_c *)o)->EnterTornado(this) != 0)
                    mCaughtActor = o;
            }
        }
    }
    mdCcAc_c.Clear();
    mdCcAc_c.Update();
    Matrix4x3_FromTranslation(&mAnmModel.mat4x3, mPos.x >> 3, mPos.y >> 3, mPos.z >> 3);
    mAnmModel.dExtFrameCtrl_c::Advance();
    mTextureTransformer.Advance();
    return 1;
}

int daTor_c::InitResources()
{
    mAnmModel.SetFile(dExtSimpleModel_c::LoadFile(gSandTornadoModelFile), 1, TOR_SAND_TORNADO_POLYGON_ID);
    dExtFrameCtrl_c::LoadFile(gSandTornadoAnimationFile);
    mAnmModel.SetMaterialPolygonIdAt(TOR_MATERIAL_POLYGON_ID, 1);
    mAnmModel.SetAnim((BCA_File *)((void *)gSandTornadoAnimationFile.filePtr), ANIM_LOOP, FX32_ONE, 0);
    dExtAnmTexSRT_c::Prepare(*(BMD_File *)gSandTornadoModelFile.filePtr, sTorTexAnim);
    mTextureTransformer.SetFile(sTorTexAnim, ANIM_LOOP, FX32_ONE, 0);
    mdCcAc_c.Init(this, 0, 0, DCC_CHAR_MOVEMENT | DCC_ENEMY, 0);
    mWithMeshClsn.Init(this, FX32_CONST(80), FX32_CONST(80), 0, 0);

    mHomePos.x = mPos.x;
    mHomePos.y = mPos.y;
    mHomePos.z = mPos.z;
    mSpinPhase = 0;
    mState = TOR_STATE_WAIT;
    mTriggerCount = 0;
    mVertAccel = -FX32_CONST(1.0);
    mTerminalVelocity = -FX32_CONST(30);
    {
        unsigned int t = param1 & TOR_CHASE_RANGE_UNSET;
        if (t == TOR_CHASE_RANGE_UNSET)
            mChaseRange = FX32_CONST(1500);
        else
            mChaseRange = t * FX32_CONST(100);
    }
    mParticleHandle0 = 0;
    mParticleHandle1 = 0;
    return 1;
}

daTor_c *daTor_c_classInit() {
    return new daTor_c();
}

u8 sTorBssTail[0x10];
