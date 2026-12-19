enum daDgr_c_AssetId { ASSET_DONGURU_BMD = 0x02da, ASSET_DONGURU_KCL = 0x02db };

#include "engine/collision/surface_params.h"
#include "game/game_common.h"
#include "game/actor/spawn_params.h"
#include "game/actors/enemy/spindel.h"
#include "engine/file/shared_file_ref.h"
#include "engine/particle/particle_engine.h"
#include "engine/math/calc.h"
#include "engine/math/matrix_stack.h"
#include "nitro/fx/fx_trigonometry.h"

enum {
    kYoshiEggActorID = 9,
    kHoldFrames = 32,
    kRollStages = 20,
    kGrindSound = 0x65,
    kDustEffect = 0x2d,
    kQuakeMagnitude = 0x3e8000,
    kDustReach = 100,
    kBobScale = 23,
    kDustDrop = 0xb9000,
    kRollZStep = 0x14000,
    kRollAngleStep = 0x400,
    kGrindAngleMask = 0x1fff,
    kGrindWindow = 0x320
};

extern ModelFile gDonguruModelFile;
extern ClsnFile gDonguruCollisionFile;

extern CLPS_Block sDgrClps;

void PlayBank3SoundAtPosition(unsigned int, const Vector3 *);

daDgr_c *daDgr_c_classInit() {
    return new daDgr_c();
}

extern "C" SpawnInfo<daDgr_c> g_profile_DONGURU = {
    daDgr_c_classInit, 0x00a3, 0x0049, 0x12000002, 0, 0x00320000, 0x02000000, 0x02000000,
};

s32 daDgr_c::InitResources() {
    UpdateModelMatrix();
    UpdateClsnMatrix();
    {
        BMD_File *bmd = dExtSimpleModel_c::LoadFile(gDonguruModelFile);
        mModel.SetFile(bmd, 1, -1);
    }
    {
        KCL_File *kcl = dBgW_Kc::LoadFile(gDonguruCollisionFile);
        mMeshCollider.SetFile(kcl, mClsnMat, FX32_CONST(1.0), mAngle.y, sDgrClps);
    }
    mMeshCollider.SetBeforeClsnCallback(&dBgW::UpdatePosAndAngs);
    mAngle.y = 0;
    mBasePosY = mPos.y;
    mAngleXSpeed = 0;
    mPhaseTimer = 0;
    mRollStage = 0;
    mRollDir = 0;
    mDustParticle2 = 0;
    mDustParticle1 = mDustParticle2;
    return 1;
}

s32 daDgr_c::Behavior() {
    Vector3 dustPos;
    Vector3 quakePos;
    s32 speedDivisor;
    s32 rollFrames;

    if (mRollStage == -1) {
        if (mPhaseTimer == kHoldFrames) {
            mRollStage = 0;
            mPhaseTimer = 0;
        } else {
            mPhaseTimer++;
            mSpeed.z = 0;
            mAngleXSpeed = 0;
            UpdateModelMatrix();
            if (IsClsnInRange(0, 0))
                UpdateClsnMatrix();
            return 1;
        }
    }

    speedDivisor = 10  - mRollStage;
    if (speedDivisor < 0)
        speedDivisor *= -1;
    speedDivisor = speedDivisor - 6;
    if (speedDivisor < 0)
        speedDivisor = 0;

    if (mPhaseTimer == speedDivisor + 8 ) {
        mPhaseTimer = 0;
        mRollStage++;
        if (mRollStage == kRollStages) {
            mRollDir ^= 1;
            mRollStage = -1;
        }
    }

    if ((u32)(speedDivisor - 3) <= 1u )
        speedDivisor = 4;
    else if ((u32)(speedDivisor - 1) <= 1u)
        speedDivisor = 2;
    else if (speedDivisor == 0)
        speedDivisor = 1;

    rollFrames = speedDivisor << 3;

    if (mPhaseTimer < rollFrames) {
        if (mRollDir == 0) {
            mSpeed.z = kRollZStep / speedDivisor;
            mAngleXSpeed = (s16)(kRollAngleStep / speedDivisor);
        } else {
            mSpeed.z = (-kRollZStep) / speedDivisor;
            mAngleXSpeed = (s16)((-kRollAngleStep) / speedDivisor);
        }

        mPos.z += mSpeed.z;
        mAngle.x += mAngleXSpeed;
        if ((mAngle.x & kGrindAngleMask) < kGrindWindow && mAngleXSpeed != 0)
            PlayBank3SoundAtPosition(kGrindSound, &mCamSpacePos);

        {
            s32 bob = FX_SinIdx((u16)(s16)(mAngle.x << 2) >> 4) * kBobScale;
            if (bob < 0)
                bob *= -1;
            mPos.y = mBasePosY + bob;
        }

        if (mPhaseTimer == rollFrames - 1) {
            quakePos = mPos;
            Earthquake(quakePos, kQuakeMagnitude);
        }

        dustPos = mPos;
        {
            s32 along;
            s32 across;
            across = FX_CosIdx((u16)mAngle.y >> 4);
            dustPos.x = across * kDustReach + mPos.x;
            dustPos.y = mBasePosY - kDustDrop;
            along = FX_SinIdx((u16)mAngle.y >> 4);
            dustPos.z = along * kDustReach + mPos.z;
            mDustParticle1 = Particle::System::New(
                mDustParticle1, kDustEffect, dustPos.x, dustPos.y, dustPos.z,
                (const Vector3_16f *)((void *)0), (dPa_c::level_c::callback_c *)((void *)0));
        }
        {
            s32 along;
            s32 across;
            across = FX_CosIdx((u16)mAngle.y >> 4);
            dustPos.x = mPos.x - across * kDustReach;
            along = FX_SinIdx((u16)mAngle.y >> 4);
            dustPos.z = mPos.z - along * kDustReach;
            mDustParticle2 = Particle::System::New(
                mDustParticle2, kDustEffect, dustPos.x, dustPos.y, dustPos.z,
                (const Vector3_16f *)((void *)0), (dPa_c::level_c::callback_c *)((void *)0));
        }
    }

    UpdateModelMatrix();
    if (IsClsnInRange(0, 0) || EnableClsnNearEgg())
        UpdateClsnMatrix();

    mPhaseTimer++;
    return 1;
}

s32 daDgr_c::Render() {
    mModel.Render(0);
    return 1;
}

s32 daDgr_c::CleanupResources() {
    gDonguruModelFile.Release();
    gDonguruCollisionFile.Release();
    if (mMeshCollider.IsEnabled())
        mMeshCollider.Disable();
    return 1;
}

void daDgr_c::UpdateModelMatrix() {
    Matrix4x3_FromRotationX(&mModel.mat4x3, mAngle.x);
    mModel.mat4x3.t.x = mPos.x >> 3;
    mModel.mat4x3.t.y = mPos.y >> 3;
    mModel.mat4x3.t.z = mPos.z >> 3;
}

void daDgr_c::UpdateClsnMatrix() {
    mClsnMat = mModel.mat4x3;
    mClsnMat.t.x = mPos.x;
    mClsnMat.t.y = mPos.y;
    mClsnMat.t.z = mPos.z;
    mMeshCollider.Transform(mClsnMat, mAngle.y);
}

int daDgr_c::EnableClsnNearEgg() {
    dActor_c *egg = ClosestWithActorID(kYoshiEggActorID);
    if (egg != 0) {
        Vector3 aimPos = mPos;
        aimPos.y += OnAimedAtWithEgg();
        if (Vec3_Dist(&mPos, &egg->mPos) < (mClipRadius << 3)) {
            if (!mMeshCollider.IsEnabled()) {
                mMeshCollider.Enable(this);
                return 1;
            }
        }
    }
    return 0;
}

ModelFile gDonguruModelFile(ASSET_DONGURU_BMD);
ClsnFile gDonguruCollisionFile(ASSET_DONGURU_KCL);
