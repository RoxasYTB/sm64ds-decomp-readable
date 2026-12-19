enum daObjKm2_Nobiru_c_AssetId { ASSET_KM2_NOBIRU_BMD = 0x0663, ASSET_KM2_NOBIRU_KCL = 0x0664 };

#include "game/game_decls.h"
#include "game/actors/platform/fire_sea_extending_platform.h"
#include "engine/file/shared_file_ref.h"
#include "engine/math/matrix_stack.h"

#define OBJ_KM2_NOBIRU_SCALE_STEP 8
#define OBJ_KM2_NOBIRU_EDGE_TOLERANCE_SHIFT 4
#pragma defer_codegen off

extern ClsnFile PoleLift_ClsnFile;
extern ModelFile PoleLift_ModelFile;
extern CLPS_Block sObjKm2NobiruClps;

daObjKm2_Nobiru_c::~daObjKm2_Nobiru_c() {}

void daObjKm2_Nobiru_c::UpdateColliderTransform() {
    Matrix4x3_FromRotationY(&mColliderTransform, mAngle.y);
    mColliderTransform.t.x = mPos.x;
    mColliderTransform.t.y = mPos.y;
    mColliderTransform.t.z = mPos.z;
}

void daObjKm2_Nobiru_c::UpdateModelTransform() {
    Matrix4x3_FromRotationY(&mModel.mat4x3, mAngle.y);
    mModel.mat4x3.t.x = mPos.x >> 3;
    mModel.mat4x3.t.y = mPos.y >> 3;
    mModel.mat4x3.t.z = mPos.z >> 3;
}

int daObjKm2_Nobiru_c::CleanupResources() {
    mCollider.Disable();
    PoleLift_ModelFile.Release();
    PoleLift_ClsnFile.Release();
    return 1;
}

void daObjKm2_Nobiru_c::OnPendingDestroy() {}

int daObjKm2_Nobiru_c::Render() {
    Vector3 scale;
    scale.x = FX32_ONE;

    scale.y = mCollider.GetScaleY();
    scale.z = FX32_ONE;
    mModel.Render(&scale);
    return 1;
}

int daObjKm2_Nobiru_c::Behavior() {
    s32 scaleY = mCollider.GetScaleY();
    if (mGrowing) {
        mCollider.SetScaleY(scaleY + OBJ_KM2_NOBIRU_SCALE_STEP);
        if (mCollider.GetScaleY() > FX32_CONST(1.0))
            mGrowing = 0;
    } else {
        mCollider.SetScaleY(scaleY - OBJ_KM2_NOBIRU_SCALE_STEP);
        if (mCollider.GetScaleY() < FX32_CONST(0.5))
            mGrowing = 1;
    }
    return 1;
}

int daObjKm2_Nobiru_c::InitResources() {
    mModel.SetFile(dExtSimpleModel_c::LoadFile(PoleLift_ModelFile), 1, -1);
    UpdateModelTransform();
    UpdateColliderTransform();

    mCollider.SetFile(dBgW_Kc::LoadFile(PoleLift_ClsnFile), mColliderTransform, FX32_CONST(1.0), mAngle.y,
                      sObjKm2NobiruClps);
    mCollider.SetEdgeToleranceShift(OBJ_KM2_NOBIRU_EDGE_TOLERANCE_SHIFT);
    mCollider.tolerantWallEdges = true;
    mCollider.Enable(this);
    mGrowing = 1;
    return 1;
}

daObjKm2_Nobiru_c *daObjKm2_Nobiru_c_classInit() {
    return new daObjKm2_Nobiru_c();
}

ModelFile PoleLift_ModelFile(ASSET_KM2_NOBIRU_BMD);
ClsnFile PoleLift_ClsnFile(ASSET_KM2_NOBIRU_KCL);
