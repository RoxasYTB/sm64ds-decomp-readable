#include "game/game_common.h"
#include "game/game_mode.h"
#include "game/actor/spawn_params.h"
#include "game/actors/item/wing_feather.h"
#include "game/player/player_actor.h"
#include "game/camera/camera.h"
#include "engine/file/shared_file_ref.h"
#include "engine/collision/terrain_query_ground.h"
#include "nitro/fx/fx_types.h"
#include "nitro/fx/fx_trigonometry.h"
#include "engine/math/approach_helpers.h"
#include "engine/math/calc.h"
#include "engine/math/matrix_stack.h"
#include "engine/particle/particle_engine.h"
#include "engine/particle/particle_effect_ids.h"

#define ACTOR_PLAYER 191

#define FEATHER_FALL_ACCEL 0x199
#define FEATHER_LIFE_FRAMES 180
#define FEATHER_SWAY_STEP 0x50
#define FEATHER_GROUND_BRAKE 0x555
#define FEATHER_DRIFT_STEP 0x332
#define FEATHER_BLINK_FRAMES 0x2d
#define FEATHER_POS_SHIFT 3
#define FEATHER_SHADOW_ALPHA 0xf
#define FEATHER_SHADOW_SHRINK 0x180

extern ModelFile gFeatherModelFile;
extern unsigned char gGameMode;
extern dCamera_c *gCamera;

daFeather_c *daFeather_c_classInit(void) {
    return new daFeather_c();
}

extern "C" SpawnInfo<daFeather_c> g_profile_FEATHER = {
    daFeather_c_classInit,
    0x0159,
    0x0159,
    0x00000002,
    0x00060000,
    0x00200000,
    0x01000000,
    0x01000000,
};

int daFeather_c::InitResources() {
    BMD_File *bmd;
    int b;

    bmd = dExtSimpleModel_c::LoadFile(gFeatherModelFile);
    if (!mModel.SetFile(bmd, 1, 1))
        return 0;
    if (!mShadowModel.InitCylinder())
        return 0;

    mVertAccel = -FEATHER_FALL_ACCEL;
    mTerminalVelocity = -FX32_CONST(40);
    mdCcAc_c.Init(this, FX32_CONST(110), FX32_CONST(110), DCC_CHAR_MOVEMENT | DCC_COLLECTABLE, 0);
    UpdateModelAndShadow();
    mWithMeshClsn.Init(this, FX32_CONST(40), FX32_CONST(10), 0, 0);

    mAngle.x = DEG(90);
    mAngle.z = -DEG(90);
    b = (gGameMode == GAME_MODE_VS);
    if (!b) {
        mAngle.y = gCamera->mAngleY + DEG(90);
    }
    mLifeTimer = FEATHER_LIFE_FRAMES;
    mSpeed.y = FX32_CONST(3);
    return 1;
}

static inline int IsPlayerActor(dActor_c *actor) {
    return actor->actorID == ACTOR_PLAYER;
}

static inline int IsVsMode(void) {
    return gGameMode == GAME_MODE_VS;
}

int daFeather_c::Behavior() {
    {
        if (!IsVsMode()) {
            daPly_c *p = ClosestPlayer();
            if (p->param1 != PLAYER_CHAR_MARIO || p->IsCollectingCap() != 0) {
                SmallPoofDust();
                MarkForDestruction();
                return 1;
            }
        }
    }

    mParticle = Particle::System::New(mParticle, kPtclFeather, mPos.x, mPos.y, mPos.z, 0, 0);

    UpdatePos(0);
    dBgCh_Actr_UpdateContinuous_Veneer(&mWithMeshClsn);

    if (mWithMeshClsn.IsOnGround() != 0) {
        ApproachLinear2(mSwayAngle, 0, FEATHER_SWAY_STEP);
        ApproachLinear(mHorzSpeed, 0, FEATHER_GROUND_BRAKE);
        if (DecIfAbove0_Byte(&mLifeTimer) == 0) {
            Particle::System::NewSimple(kPtclItemVanish, mPos.x, mPos.y, mPos.z);
            MarkForDestruction();
        }
    } else {
        mSwayAngle += DEG(5.625);
        mHorzSpeed = FX_MUL(mDriftSpeed, FX_CosIdx((u16)mSwayAngle >> 4));
    }

    ApproachLinear(mDriftSpeed, FX32_CONST(16), FEATHER_DRIFT_STEP);

    mAngle.x = FX_SinIdx((u16)mSwayAngle >> 4) + DEG(90);
    mAngle.z = FX_CosIdx((u16)mSwayAngle >> 4) * 2 - DEG(135);

    {
        if (!IsVsMode()) {
            mAngle.y = gCamera->mAngleY + DEG(90);
        }
    }

    u32 id = mdCcAc_c.otherOwner;
    if (id != 0) {
        dActor_c *a = dActor_c::FindWithID(id);
        if (a != 0) {
            if (IsPlayerActor(a)) {
                ((daPly_c *)a)->InitWingFeathers(true);
                Particle::System::NewSimple(kPtclItemVanish, mPos.x, mPos.y, mPos.z);
                MarkForDestruction();
                return 1;
            }
        }
    }

    mdCcAc_c.Clear();
    mdCcAc_c.Update();
    UpdateModelAndShadow();
    return 1;
}

int daFeather_c::Render() {
    u8 b = mLifeTimer;
    if (b < FEATHER_BLINK_FRAMES && (b & 1) != 0)
        return 1;
    mModel.Render(0);
    return 1;
}

int daFeather_c::CleanupResources() {
    gFeatherModelFile.Release();
    return 1;
}

void daFeather_c::UpdateModelAndShadow() {
    Vector3 pos;
    Vector3 v;
    int b;

    Vec3_Asr(&v, &mPos, FEATHER_POS_SHIFT);
    Matrix4x3_FromTranslation(&gScratchMtx, v.x, v.y, v.z);
    Matrix4x3_ApplyInPlaceToRotationY(&gScratchMtx, mAngle.y);
    Matrix4x3_ApplyInPlaceToRotationZ(&gScratchMtx, mAngle.z);
    Matrix4x3_ApplyInPlaceToRotationX(&gScratchMtx, mAngle.x);
    mModel.mat4x3 = gScratchMtx;

    b = (gGameMode == GAME_MODE_VS);
    if (b) {
        Matrix4x3_FromRotationY(&mShadowMtx, mAngle.y);
        mShadowMtx.t.x = mPos.x >> 3;
        mShadowMtx.t.y = mPos.y >> 3;
        mShadowMtx.t.z = mPos.z >> 3;
        DropShadowRadHeight(mShadowModel, mShadowMtx, FX32_CONST(150), FX32_CONST(800), FEATHER_SHADOW_ALPHA);
        return;
    }

    {
        int r5;
        int r4;

        dBgCh_Gnd rg;
        pos.x = mPos.x;
        pos.y = mPos.y;
        pos.z = mPos.z;
        pos.y = pos.y + FX32_CONST(20);
        rg.SetObjAndPos(pos, this);
        rg.DetectClsn();

        r5 = mPos.y - rg.clsnY;
        if (r5 <= FX32_ONE)
            r5 = FX32_ONE;
        r4 = FX32_CONST(150) - FX_MUL(r5, FEATHER_SHADOW_SHRINK);
        if (r4 < FX32_CONST(10))
            r4 = FX32_CONST(10);

        Matrix4x3_FromRotationY(&mShadowMtx, mAngle.y);
        mShadowMtx.t.x = mPos.x >> 3;
        mShadowMtx.t.y = mPos.y >> 3;
        mShadowMtx.t.z = mPos.z >> 3;
        DropShadowRadHeight(mShadowModel, mShadowMtx, r4, r5 + FX32_CONST(40), FEATHER_SHADOW_ALPHA);
    }
}
