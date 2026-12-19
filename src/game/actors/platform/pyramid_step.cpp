enum daObjDpBrock_c_AssetId { ASSET_DP_BROCK_BMD = 0x05df, ASSET_DP_BROCK_KCL = 0x05e0 };

#include "engine/collision/surface_params.h"
#include "game/actor/spawn_params.h"
#include "game/actors/platform/pyramid_step.h"
#include "engine/file/shared_file_ref.h"
#include "engine/math/matrix_stack.h"

#define DP_BROCK_PARAM_PHASE_MASK 3
#define DP_BROCK_PHASE_TOP 0
#define DP_BROCK_PHASE_HALFWAY 1
#define DP_BROCK_PHASE_BOTTOM 2

extern ModelFile gDpBrockModelFile;
extern ClsnFile gDpBrockCollisionFile;

extern CLPS_Block sObjDpBrockClps;

enum {
    kSinking = 0,
    kRising = 1,
    kFramesPerState = 100,
    kVertStep = 0x5000,
    kHalfDrop = 0xfa000,
    kFullDrop = 0x1f4000
};

daObjDpBrock_c *daObjDpBrock_c_classInit() {
    return new daObjDpBrock_c();
}

extern "C" SpawnInfo<daObjDpBrock_c> g_profile_DP_BROCK = {
    daObjDpBrock_c_classInit,
    0x0057,
    0x00f6,
    0x00000002,
    0x000fa000,
    0x001f4000,
    0x01900000,
    0x00c80000,
};

int daObjDpBrock_c::InitResources() {
    mStepModel.SetFile(dExtSimpleModel_c::LoadFile(gDpBrockModelFile), 1, -1);
    UpdateStepModelPosAndRotY();
    UpdateStepClsnPosAndRot();
    mMeshCollider.SetFile(dBgW_Kc::LoadFile(gDpBrockCollisionFile), mClsnMat2, FX32_CONST(1.0), mAngle.y,
                          sObjDpBrockClps);
    mMeshCollider.SetBeforeClsnCallback(&dBgW::UpdatePosWithTransform);

    int phase = param1 & DP_BROCK_PARAM_PHASE_MASK;
    mSpeed.y = -kVertStep;
    mState = kSinking;
    mStateTimer = 0;
    switch (phase) {
    case DP_BROCK_PHASE_TOP:
        break;
    case DP_BROCK_PHASE_HALFWAY:
        mPos.y -= kHalfDrop;
        mStateTimer += kFramesPerState / 2;
        break;
    case DP_BROCK_PHASE_BOTTOM:
        mPos.y -= kFullDrop;
        mState = kRising;
        mSpeed.y = kVertStep;
        break;
    }
    return 1;
}

int daObjDpBrock_c::Behavior() {
    switch (mState) {
    case kSinking:
        if (mStateTimer == kFramesPerState) {
            mState = kRising;
            mSpeed.y = kVertStep;
            mStateTimer = 0;
        }
        break;
    case kRising:
        if (mStateTimer == kFramesPerState) {
            mState = kSinking;
            mSpeed.y = -kVertStep;
            mStateTimer = 0;
        }
        break;
    }
    mStateTimer++;
    mPos.y += mSpeed.y;
    UpdateStepModelPosAndRotY();
    if (IsClsnInRange(0, 0))
        UpdateStepClsnPosAndRot();
    return 1;
}

int daObjDpBrock_c::Render() {
    mStepModel.Render(0);
    return 1;
}

int daObjDpBrock_c::CleanupResources() {
    mMeshCollider.Disable();
    gDpBrockModelFile.Release();
    gDpBrockCollisionFile.Release();
    return 1;
}

void daObjDpBrock_c::UpdateStepModelPosAndRotY() {
    Matrix4x3_FromRotationY(&mStepModel.mat4x3, mAngle.y);
    mStepModel.mat4x3.t.x = mPos.x >> 3;
    mStepModel.mat4x3.t.y = mPos.y >> 3;
    mStepModel.mat4x3.t.z = mPos.z >> 3;
}

void daObjDpBrock_c::UpdateStepClsnPosAndRot() {
    Matrix4x3_FromRotationY(&mClsnMat2, mAngle.y);
    mClsnMat2.t.x = mPos.x;
    mClsnMat2.t.y = mPos.y;
    mClsnMat2.t.z = mPos.z;
    mMeshCollider.Transform(mClsnMat2, mAngle.y);
}

ModelFile gDpBrockModelFile(ASSET_DP_BROCK_BMD);
ClsnFile gDpBrockCollisionFile(ASSET_DP_BROCK_KCL);
