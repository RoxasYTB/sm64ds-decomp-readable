enum d_a_obj_wakame_AssetId { ASSET_OBJ_WAKAME_BMD = 0x0495, ASSET_OBJ_WAKAME_WAIT_BCA = 0x0496 };

#include "game/actors/object/seaweed.h"
#include "game/actor/spawn_params.h"
#include "engine/file/shared_file_ref.h"
#include "engine/math/matrix_stack.h"

extern ModelFile gObjWakameModelFile;
extern AnimFile gObjWakameWaitAnimationFile;

daObjWakame_c *daObjWakame_c_classInit(void) {
    return new daObjWakame_c();
}

extern "C" SpawnInfo<daObjWakame_c> g_profile_WAKAME = {
    daObjWakame_c_classInit,
    0x0128,
    0x00a9,
    0x00000003,
    0x00060000,
    0x00150000,
    0x02000000,
    0,
};

s32 daObjWakame_c::InitResources() {
    BMD_File *m = dExtSimpleModel_c::LoadFile(gObjWakameModelFile);
    mAnmModel.SetFile(m, 1, -1);
    BCA_File *a = dExtFrameCtrl_c::LoadFile(gObjWakameWaitAnimationFile);
    mAnmModel.SetAnim(a, ANIM_LOOP, FX32_ONE, 0);
    UpdateModelTransform();
    return 1;
}

s32 daObjWakame_c::Behavior() {
    mAnmModel.Advance();
    return 1;
}

s32 daObjWakame_c::Render() {
    mAnmModel.Render(0);
    return 1;
}

s32 daObjWakame_c::CleanupResources() {
    gObjWakameModelFile.Release();
    gObjWakameWaitAnimationFile.Release();
    return 1;
}

void daObjWakame_c::UpdateModelTransform() {
    Matrix4x3_FromRotationY(&mAnmModel.mat4x3, mAngle.y);
    mAnmModel.mat4x3.t.x = mPos.x >> 3;
    mAnmModel.mat4x3.t.y = mPos.y >> 3;
    mAnmModel.mat4x3.t.z = mPos.z >> 3;
}

ModelFile gObjWakameModelFile(ASSET_OBJ_WAKAME_BMD);
AnimFile gObjWakameWaitAnimationFile(ASSET_OBJ_WAKAME_WAIT_BCA);
