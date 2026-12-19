enum daObjC1Peach_c_AssetId {
    ASSET_C1_PEACH_BMD = 0x05ae
};

#include "game/actor/spawn_params.h"
#include "game/actors/object/peach_painting.h"
#include "engine/file/shared_file_ref.h"
#include "nitro/fx/fx_types.h"
#include "engine/math/matrix_stack.h"
#include "nitro/fx/fx_coprocessor.h"

#define OBJ_C1_PEACH_OPACITY_FULL 0xff

extern "C" {
extern ModelFile gC1PeachModelFile;
}

daObjC1Peach_c *daObjC1Peach_c_classInit() {
    return new daObjC1Peach_c();
}

int daObjC1Peach_c::InitResources()
{
    mModel.SetFile(dExtSimpleModel_c::LoadFile(gC1PeachModelFile), 1, -1);
    mOpacity = OBJ_C1_PEACH_OPACITY_FULL;
    UpdateModelTransform();
    return 1;
}

int daObjC1Peach_c::Behavior()
{
    int distance = DistToCPlayer();
    if (distance >= FX32_CONST(3600)) {
        mOpacity = OBJ_C1_PEACH_OPACITY_FULL;
    } else if (distance <= FX32_CONST(3060)) {
        mOpacity = 0;
    } else {
        int fraction = FX_Div(distance - FX32_CONST(3060), FX32_CONST(540));
        int opacity = FX_MUL(fraction, OBJ_C1_PEACH_OPACITY_FULL);
        mOpacity = (u8)(opacity >> 3);
    }

    mModel.ApplyOpacity(mOpacity, 1);
    return 1;
}

int daObjC1Peach_c::Render()
{
    if (mOpacity == 0)
        return 1;

    mModel.Render(0);
    return 1;
}

int daObjC1Peach_c::CleanupResources()
{
    gC1PeachModelFile.Release();
    return 1;
}

void daObjC1Peach_c::UpdateModelTransform()
{
    Matrix4x3_FromRotationY(&mModel.mat4x3, mAngle.y);
    mModel.mat4x3.t.x = mPos.x >> 3;
    mModel.mat4x3.t.y = mPos.y >> 3;
    mModel.mat4x3.t.z = mPos.z >> 3;
}

ModelFile gC1PeachModelFile(ASSET_C1_PEACH_BMD);

extern "C" SpawnInfo<daObjC1Peach_c> g_profile_C1_PEACH = {
    daObjC1Peach_c_classInit, 38, 325, 0x00000000, 0x00000000, 0x00001000, 0x00000000, 0x00000000};

extern "C" {
u32 sC1PeachBssTail[2];
}

#pragma explicit_zero_data on
extern "C" u32 sC1PeachZeroData[7] = {0, 0, 0, 0, 0, 0, 0};
#pragma explicit_zero_data off
