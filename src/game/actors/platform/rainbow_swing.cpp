enum d_a_obj_rc_buranko_AssetId { ASSET_RC_BURANKO_BMD = 0x0695, ASSET_RC_BURANKO_KCL = 0x0696 };

#include "game/game_common.h"
#include "game/actors/platform/rainbow_swing.h"
#include "engine/file/shared_file_ref.h"
#include "engine/collision/terrain_world.h"
#include "engine/math/matrix_stack.h"

#define OBJ_RC_BURANKO_SWING_ACCEL 4
struct KCL_File;
extern ClsnFile gRcBurankoCollisionFile;
extern ModelFile gRcBurankoModelFile;
extern CLPS_Block sObjRcBurankoClps;

daObjRcBuranko_c *daObjRcBuranko_c_classInit() {
    return new daObjRcBuranko_c();
}

int daObjRcBuranko_c::InitResources() {
    mModel.SetFile(dExtSimpleModel_c::LoadFile(gRcBurankoModelFile), 1, -1);

    mAngle.z = DEG(45);
    UpdateModelMatrix();
    UpdateClsnPosAndRot();

    KCL_File *kcl = dBgW_Kc::LoadFile(gRcBurankoCollisionFile);
    mMeshCollider.SetFile(kcl, mClsnMat, FX32_CONST(1.0), mAngle.y, sObjRcBurankoClps);

    mMeshCollider.SetBeforeClsnCallback(&dBgW::UpdatePosWithTransform);

    return 1;
}

int daObjRcBuranko_c::Behavior() {
    if (mAngle.z < 0)
        mSwingVelZ += OBJ_RC_BURANKO_SWING_ACCEL;
    else
        mSwingVelZ -= OBJ_RC_BURANKO_SWING_ACCEL;

    mAngle.z += mSwingVelZ;

    UpdateModelMatrix();
    if (IsClsnInRange(0, 0))
        UpdateClsnPosAndRot();

    return 1;
}

int daObjRcBuranko_c::Render() {
    mModel.Render(0);
    return 1;
}

int daObjRcBuranko_c::CleanupResources() {
    if (mMeshCollider.IsEnabled())
        mMeshCollider.Disable();

    gRcBurankoModelFile.Release();
    gRcBurankoCollisionFile.Release();
    return 1;
}

void daObjRcBuranko_c::UpdateModelMatrix() {
    Matrix4x3_FromRotationXYZExt(&mModel.mat4x3, mAngle.x, mAngle.y, mAngle.z);

    mModel.mat4x3.t.x = mPos.x >> 3;
    mModel.mat4x3.t.y = mPos.y >> 3;
    mModel.mat4x3.t.z = mPos.z >> 3;
}

ModelFile gRcBurankoModelFile(ASSET_RC_BURANKO_BMD);
ClsnFile gRcBurankoCollisionFile(ASSET_RC_BURANKO_KCL);
