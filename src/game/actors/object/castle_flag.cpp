enum d_a_mc_flag_AssetId { ASSET_MC_FLAG_BMD = 0x068d, ASSET_MC_FLAG_WAIT_BCA = 0x068e };

#include "game/actors/object/castle_flag.h"
#include "engine/file/shared_file_ref.h"
#include "engine/math/matrix_stack.h"
#include "game/actor/spawn_params.h"

extern ModelFile gMcFlagModelFile;
extern AnimFile gMcFlagWaitAnimationFile;

daMcFlag_c *daMcFlag_c_classInit() {
    return new daMcFlag_c();
}

s32 daMcFlag_c::InitResources() {
    mAnmModel.SetFile(dExtSimpleModel_c::LoadFile(gMcFlagModelFile), 1, -1);
    mAnmModel.SetAnim(dExtFrameCtrl_c::LoadFile(gMcFlagWaitAnimationFile), ANIM_LOOP, FX32_ONE, 0);
    return 1;
}

s32 daMcFlag_c::Behavior() {
    mAnmModel.Advance();
    Matrix4x3_FromRotationY(&mAnmModel.mat4x3, mAngle.y);
    mAnmModel.mat4x3.t.x = mPos.x >> 3;
    mAnmModel.mat4x3.t.y = mPos.y >> 3;
    mAnmModel.mat4x3.t.z = mPos.z >> 3;
    return 1;
}

s32 daMcFlag_c::Render() {
    mAnmModel.Render(0);
    return 1;
}

s32 daMcFlag_c::CleanupResources() {
    gMcFlagModelFile.Release();
    gMcFlagWaitAnimationFile.Release();
    return 1;
}

ModelFile gMcFlagModelFile(ASSET_MC_FLAG_BMD);
AnimFile gMcFlagWaitAnimationFile(ASSET_MC_FLAG_WAIT_BCA);

extern "C" {
u32 sMcFlagBssTail[2];
}

extern "C" SpawnInfo<daMcFlag_c> g_profile_MC_FLAG = {
    daMcFlag_c_classInit, 342, 342, 0x20000003, 0x000c8000, 0x000c8000, 0x03000000, 0x00000000};

#pragma explicit_zero_data on
extern "C" u32 sMcFlagZeroData[1] = {0};
#pragma explicit_zero_data off
