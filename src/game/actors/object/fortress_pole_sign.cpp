enum d_a_obj_bk_billboard_AssetId { ASSET_BK_BILLBORD_BMD = 0x0588 };

#include "game/actors/object/fortress_pole_sign.h"
#include "engine/file/shared_file_ref.h"
#include "engine/math/matrix_stack.h"

extern ModelFile gBkBillbordModelFile;

daObjBkBillboard_c *daObjBkBillboard_c_classInit() {
    return new daObjBkBillboard_c();
}

s32 daObjBkBillboard_c::InitResources() {
    BMD_File *file = dExtSimpleModel_c::LoadFile(gBkBillbordModelFile);
    mModel.SetFile(file, 1, -1);
    UpdateModelMatrix();
    return 1;
}

s32 daObjBkBillboard_c::Render() {
    mModel.Render(0);
    return 1;
}

s32 daObjBkBillboard_c::CleanupResources() {
    gBkBillbordModelFile.Release();
    return 1;
}

void daObjBkBillboard_c::UpdateModelMatrix() {
    Matrix4x3_FromRotationY(&mModel.mat4x3, mAngle.y);
    mModel.mat4x3.t.x = mPos.x >> 3;
    mModel.mat4x3.t.y = mPos.y >> 3;
    mModel.mat4x3.t.z = mPos.z >> 3;
}

ModelFile gBkBillbordModelFile(ASSET_BK_BILLBORD_BMD);
