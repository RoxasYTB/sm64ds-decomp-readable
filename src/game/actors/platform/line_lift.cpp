enum d_a_linelift2_AssetId {
    ASSET_KM2_SUSUMU_BMD = 0x0669,
    ASSET_KM2_SUSUMU_KCL = 0x066a,
    ASSET_KM3_RIFT_BMD = 0x0683,
    ASSET_KM3_RIFT_KCL = 0x0684
};

#include "game/actors/platform/line_lift.h"
#include "engine/file/shared_file_ref.h"
#include "engine/collision/terrain_world.h"
#include "nitro/fx/fx_types.h"
#include "engine/math/approach_helpers.h"
#include "engine/math/calc.h"
#include "msl/msl_core.h"
#include "nitro/fx/fx_trigonometry.h"

#define LINELIFT2_CLSN_SCALE 0x199
#define LINELIFT2_PATH_ID_PARAM_MASK 15
#define LINELIFT2_TURN_BACK_NODES 2

#define STATE_WAIT 0
#define STATE_FORWARD 1
#define STATE_RETURN 2

struct Vec3;

typedef void (daLinelift2_c::*StateFunc)();

extern ClsnFile gKm3RiftCollisionFile;
extern ClsnFile gKm2SusumuCollisionFile;
extern ModelFile gKm3RiftModelFile;
extern ModelFile gKm2SusumuModelFile;
extern SharedFilePtr *const gLinelift2CollisionFiles[2] = {
    &gKm3RiftCollisionFile,
    &gKm2SusumuCollisionFile,
};
extern SharedFilePtr *const gLinelift2ModelFiles[2] = {
    &gKm3RiftModelFile,
    &gKm2SusumuModelFile,
};
extern CLPS_Block sKm3RiftClpsBlock;
extern CLPS_Block sKm2SusumuClpsBlock;
CLPS_Block *gLinelift2ClpsBlocks[2] = {
    &sKm3RiftClpsBlock,
    &sKm2SusumuClpsBlock,
};
extern StateFunc gLinelift2StateFuncs[];

enum {
    kPlayerActorID = 0xbf,
    kWaitFrames = 20,
    kRideSpeed = 0xa000,
};

static const int cSinkDepth = 0x1e000;
static const int cSinkRate = 0x5000;

daLinelift2_c *daLinelift2_c_classInit_KM3_LIFT() {
    return new daLinelift2_c();
}

daLinelift2_c *daLinelift2_c_classInit_KM2_SUSUMU() {
    return new daLinelift2_c();
}

#pragma long_calls on
void daLinelift2_c::StoodOnCallback(dBgW *collider, dActor_c *lift, dActor_c *rider) {
    ((daLinelift2_c *)lift)->OnStoodOn(rider);
}
#pragma long_calls off

void daLinelift2_c::OnStoodOn(dActor_c *rider) {
    unsigned char isPlayer = rider->actorID == kPlayerActorID;
    if (isPlayer)
        mIsPressed = 1;
}

int daLinelift2_c::InitResources() {
    mVariant = param1 >> 8;
    mModel.SetFile(dExtSimpleModel_c::LoadFile(*gLinelift2ModelFiles[mVariant]), 1, -1);

    mMeshCollider.SetFile(dBgW_Kc::LoadFile(*gLinelift2CollisionFiles[mVariant]), mClsnMat, LINELIFT2_CLSN_SCALE,
                          mAngle.y, *gLinelift2ClpsBlocks[mVariant]);

    UpdateClsnPosAndRot();
    mMeshCollider.SetBeforeClsnCallback(&dBgW::UpdatePosWithVelocity);
    mMeshCollider.SetStoodOnCallback(&StoodOnCallback);

    mPathPtr.FromID(param1 & LINELIFT2_PATH_ID_PARAM_MASK);
    mNodeCount = mPathPtr.NumNodes();
    mNodeIndex = 0;
    mBasePos.x = mPos.x;
    mBasePos.y = mPos.y;
    mBasePos.z = mPos.z;
    mPathPtr.GetNode(mTargetPos, mNodeIndex);

    if (Vec3_Equal(&mTargetPos, &mBasePos)) {
        mNodeIndex++;
        mPathPtr.GetNode(mTargetPos, mNodeIndex);
    }

    mBaseAngleY = mAngle.y;
    mSinkOffsetY = 0;
    mIsPressed = 0;
    return 1;
}

int daLinelift2_c::Behavior() {
    int old = mState;
    (this->*gLinelift2StateFuncs[old])();
    mStateTimer += 1;

    if (old != mState) {
        mStateTimer = 0;
        mMeshCollider.SetBeforeClsnCallback(0);
    } else {
        mMeshCollider.SetBeforeClsnCallback(&dBgW::UpdatePosWithVelocity);
    }
    if (mVariant == 0) {
        int saved = mPos.y;
        ApproachLinear(mSinkOffsetY, mIsPressed ? cSinkDepth : 0, cSinkRate);
        mPos.y -= mSinkOffsetY;
        mPos.y = saved;
    }
    UpdateModelPosAndRotY();
    if (IsClsnInRange(0, 0) != 0)
        UpdateClsnPosAndRot();
    mIsPressed = 0;
    return 1;
}

int daLinelift2_c::Render() {
    mModel.Render(0);
    return 1;
}

int daLinelift2_c::CleanupResources() {
    gLinelift2ModelFiles[mVariant]->Release();
    gLinelift2CollisionFiles[mVariant]->Release();
    mMeshCollider.Disable();
    return 1;
}

void daLinelift2_c::StateWait() {
    if (mIsPressed != 0) {
        if (mStateTimer <= kWaitFrames)
            return;
        mState = STATE_FORWARD;
        mHorzSpeed = kRideSpeed;
        Vector3 target, base;
        target.x = mTargetPos.x;
        target.y = mTargetPos.y;
        target.z = mTargetPos.z;
        base.x = mBasePos.x;
        base.y = mBasePos.y;
        base.z = mBasePos.z;
        SetVelocityToward(&target, &base);
        return;
    }
    mStateTimer = 0;
}

void daLinelift2_c::StateForward() {
    if (StepAlongPath() == -1) {
        mState = STATE_RETURN;
    }
    s16 old = mAngle.y;
    mAngle.y = mBaseAngleY;
    if (old != mAngle.y) {
        mMeshCollider.SetBeforeClsnCallback(0);
    } else {
        mMeshCollider.SetBeforeClsnCallback(&dBgW::UpdatePosWithVelocity);
    }
}

void daLinelift2_c::StateReturn() {
    s16 old = mAngle.y;
    mAngle.y = mBaseAngleY + DEG(180);
    if (old != mAngle.y) {
        mMeshCollider.SetBeforeClsnCallback(0);
    } else {
        mMeshCollider.SetBeforeClsnCallback(&dBgW::UpdatePosWithVelocity);
    }
    if (mVariant == 0 && mStateTimer < kWaitFrames)
        return;
    if (StepAlongPath() != -1)
        return;
    if (mVariant != 0) {
        mState = STATE_FORWARD;
        return;
    }
    mState = STATE_WAIT;
    mAngle.y = mBaseAngleY;
}

int daLinelift2_c::StepAlongPath() {
    int result;
    VEC_Add(&mPos, &mSpeed, &mPos);
    if (Vec3_Dist(&mPos, &mTargetPos) < (mHorzSpeed >> 1)) {
        result = 1;
        mBasePos.x = mTargetPos.x;
        mBasePos.y = mTargetPos.y;
        mBasePos.z = mTargetPos.z;
        mPos.x = mBasePos.x;
        mPos.y = mBasePos.y;
        mPos.z = mBasePos.z;
        if (mState == STATE_FORWARD) {
            mNodeIndex++;
            if (mNodeIndex >= mNodeCount) {
                mNodeIndex = mNodeCount - LINELIFT2_TURN_BACK_NODES;
                result = -1;
            }
        } else {
            mNodeIndex--;
            if (mNodeIndex < 0) {
                mNodeIndex = result;
                result = -1;
            }
        }
        mPathPtr.GetNode(mTargetPos, mNodeIndex);
        {
            Vector3 target, base;
            target.x = mTargetPos.x;
            target.y = mTargetPos.y;
            target.z = mTargetPos.z;
            base.x = mBasePos.x;
            base.y = mBasePos.y;
            base.z = mBasePos.z;
            SetVelocityToward(&target, &base);
        }
        return result;
    }
    ClampPosToWorldBounds();
    return 0;
}

void daLinelift2_c::SetVelocityToward(const Vector3 *to, const Vector3 *from) {
    Vector3 d;
    Vec3_Sub(&d, to, from);
    mPrevAngle.y = cstd::atan2(d.x, d.z);
    mPrevAngle.x = cstd::atan2(d.y, Vec3_HorzLen(&d));
    s32 horz = FX_MUL(mHorzSpeed, FX_CosIdx((u16)mPrevAngle.x >> 4));
    mSpeed.x = FX_MUL(horz, FX_SinIdx((u16)mPrevAngle.y >> 4));
    mSpeed.y = FX_MUL(mHorzSpeed, FX_SinIdx((u16)mPrevAngle.x >> 4));
    mSpeed.z = FX_MUL(horz, FX_CosIdx((u16)mPrevAngle.y >> 4));
}

ModelFile gKm3RiftModelFile(ASSET_KM3_RIFT_BMD);
ModelFile gKm2SusumuModelFile(ASSET_KM2_SUSUMU_BMD);
ClsnFile gKm3RiftCollisionFile(ASSET_KM3_RIFT_KCL);
ClsnFile gKm2SusumuCollisionFile(ASSET_KM2_SUSUMU_KCL);

StateFunc gLinelift2StateFuncs[3] = {
    &daLinelift2_c::StateWait,
    &daLinelift2_c::StateForward,
    &daLinelift2_c::StateReturn,
};
