enum d_a_obj_kb1_billboard_AssetId { ASSET_KB1_BALL_BMD = 0x0622 };

#include "game/actors/object/orange_ball_billboard.h"
#include "game/actor/spawn_params.h"
#include "engine/file/shared_file_ref.h"
#include "engine/math/matrix_stack.h"

ModelFile gKb1BallModelFile(ASSET_KB1_BALL_BMD);

daObjKb1Billboard_c *daObjKb1Billboard_c_classInit() {
    return new daObjKb1Billboard_c();
}

extern "C" SpawnInfo<daObjKb1Billboard_c> g_profile_KB1_BILLBOARD = {
    daObjKb1Billboard_c_classInit, 0x012d, 0x00be, 0, 0, 0x00010000, 0, 0};

int daObjKb1Billboard_c::InitResources() {
    BMD_File *file = dExtSimpleModel_c::LoadFile(gKb1BallModelFile);
    mModel.SetFile(file, 1, -1);
    UpdateModelTransform();
    return 1;
}

int daObjKb1Billboard_c::Render() {
    mModel.Render(0);
    return 1;
}

int daObjKb1Billboard_c::CleanupResources() {
    gKb1BallModelFile.Release();
    return 1;
}

void daObjKb1Billboard_c::UpdateModelTransform() {
    Matrix4x3_FromRotationY(&mModel.mat4x3, mAngle.y);
    mModel.mat4x3.t.x = mPos.x >> 3;
    mModel.mat4x3.t.y = mPos.y >> 3;
    mModel.mat4x3.t.z = mPos.z >> 3;
}
