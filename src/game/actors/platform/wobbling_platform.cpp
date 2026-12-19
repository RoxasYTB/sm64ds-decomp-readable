#pragma defer_codegen off

#include "game/actors/platform/wobbling_platform.h"
#include "engine/file/shared_file_ref.h"
#include "engine/math/calc.h"
#include "engine/math/quaternion_ops.h"

#include "engine/file/resource_spec.h"
#include "engine/math/matrix_stack.h"

#define OBJ_GURAGURA_TILT_TOWARD_SETTLE_DELAY_FRAMES 10

#define OBJ_GURAGURA_POS_SHIFT 3
#define OBJ_GURAGURA_TILT_SLERP 0x199

#define MFLAG_OFF_SCREEN 0x8

extern Quaternion gIdentityQuaternion;

static inline int IsOffScreen(dActor_c *actor) {
    return (actor->mFlags & MFLAG_OFF_SCREEN) != 0;
}

void daObjGuragura_c_EmitDeletingDestructor(daObjGuragura_c *p) {
    delete p;
}

void daObjGuragura_c_EmitDestructor(daObjGuragura_c *p) {
    p->~daObjGuragura_c();
}

void daObjGuragura_c::UpdateModelMatrix() {
    Matrix4x3 q;
    Vector3 v;
    Matrix4x3_FromQuaternion(reinterpret_cast<const Quaternion *>(mTilt), &q);
    Vec3_Asr(&v, &mPos, OBJ_GURAGURA_POS_SHIFT);
    Matrix4x3_FromTranslation(&gScratchMtx, v.x, v.y, v.z);
    MTX_Concat43(&q, &gScratchMtx, &gScratchMtx);
    Matrix4x3_ApplyInPlaceToRotationY(&gScratchMtx, mAngle.y);
    mModel.mat4x3 = gScratchMtx;
}

s32 daObjGuragura_c::CleanupResourcesFrom(ResourceDescriptor *descriptor) {
    if (mMeshCollider.IsEnabled())
        mMeshCollider.Disable();
    descriptor->model->Release();
    descriptor->collision->Release();
    return 1;
}

s32 daObjGuragura_c::Render() {
    mModel.Render(0);
    return 1;
}

s32 daObjGuragura_c::Behavior() {
    if (IsOffScreen(this)) {
        if (mMeshCollider.IsEnabled()) {
            mMeshCollider.Disable();
        }
        return 1;
    }
    if (DecIfAbove0_Byte(&mSettleDelay) == 0) {
        mTiltTarget[0] = gIdentityQuaternion.x;
        mTiltTarget[1] = gIdentityQuaternion.y;
        mTiltTarget[2] = gIdentityQuaternion.z;
        mTiltTarget[3] = gIdentityQuaternion.w;
    }
    Quaternion_SLerp(mTilt, mTiltTarget, OBJ_GURAGURA_TILT_SLERP, mTilt);
    UpdateModelMatrix();
    if (IsClsnInRange(0, 0)) {
        UpdateClsnPosAndRot();
    }
    mBumped = 0;
    return 1;
}

s32 daObjGuragura_c::InitResourcesFrom(ResourceDescriptor *descriptor) {
    mModel.SetFile(dExtSimpleModel_c::LoadFile(*descriptor->model), 1, -1);
    UpdateModelPosAndRotY();
    UpdateClsnPosAndRot();
    mMeshCollider.SetFile(dBgW_Kc::LoadFile(*descriptor->collision), mClsnMat, FX32_CONST(1.0), mAngle.y,
                          *descriptor->clps);
    mMeshCollider.SetStoodOnCallback((::StoodOnCallback)&StoodOnCallback);
    return 1;
}

void daObjGuragura_c::TiltToward(unsigned char *rider) {
    Vector3 v;
    Vector3 axis;
    mBumped = 1;
    gScratchMtx = mClsnMat;
    MTX_Inverse43(&gScratchMtx, &gScratchMtx);
    MTX_MultVec43(&((dActor_c *)rider)->mPos, &gScratchMtx, &v);
    v.y = v.y << 1;
    axis.x = 0;
    axis.z = 0;
    axis.y = FX32_ONE;
    Quaternion_FromVector3(mTiltTarget, &axis, &v);
    Quaternion_Normalize(mTiltTarget);
    mSettleDelay = OBJ_GURAGURA_TILT_TOWARD_SETTLE_DELAY_FRAMES;
}

#pragma long_calls on
void daObjGuragura_c::StoodOnCallback(void *collider, daObjGuragura_c *self, unsigned char *rider) {
    self->TiltToward(rider);
}
#pragma long_calls off
