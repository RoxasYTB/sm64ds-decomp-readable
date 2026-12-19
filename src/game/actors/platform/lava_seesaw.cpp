enum daObjFl_Seesaw_c_AssetId { ASSET_FL_SHISO_BMD = 0x0610, ASSET_FL_SHISO_KCL = 0x0611 };

#include "engine/math/matrix_types.h"
#include "game/actors/platform/lava_seesaw.h"
#include "engine/file/shared_file_ref.h"
#include "engine/collision/terrain_world.h"
#include "engine/math/calc.h"
#include "engine/math/matrix_stack.h"
#include "game/actor/spawn_params.h"

#define OBJ_FL_SEESAW_BEHAVIOR_SWING_COOLDOWN_FRAMES 30
#define OBJ_FL_SEESAW_SWING_STEP 0x10

extern ModelFile gFlShisoModelFile;
extern ClsnFile gFlShisoCollisionFile;
extern CLPS_Block sFlShisoClpsBlock;

#pragma defer_codegen off

daObjFl_Seesaw_c::~daObjFl_Seesaw_c() {}

void daObjFl_Seesaw_c::UpdateModelTransform() {
    Matrix4x3_FromRotationXYZExt(&mModel.mat4x3, mAngle.x, mAngle.y, mAngle.z);
    mModel.mat4x3.t.x = mPos.x >> 3;
    mModel.mat4x3.t.y = mPos.y >> 3;
    mModel.mat4x3.t.z = mPos.z >> 3;
}

s32 daObjFl_Seesaw_c::CleanupResources() {
    if (mMeshCollider.IsEnabled()) {
        mMeshCollider.Disable();
    }
    gFlShisoModelFile.Release();
    gFlShisoCollisionFile.Release();
    return 1;
}

s32 daObjFl_Seesaw_c::Render() {
    mModel.Render(0);
    return 1;
}

s32 daObjFl_Seesaw_c::Behavior() {
    mMeshCollider.SetClipRadius(FX32_CONST(1616));
    if (DecIfAbove0_Byte(&mSwingCooldown) == 0) {
        mAngle.x += mSwingStep;
        if (mAngle.x >= DEG(5.625) || mAngle.x <= -DEG(5.625)) {
            mSwingStep = -mSwingStep;
            mSwingCooldown = OBJ_FL_SEESAW_BEHAVIOR_SWING_COOLDOWN_FRAMES;
        }
    }
    UpdateModelTransform();
    if (IsClsnInRange(0, 0) != 0) {
        UpdateClsnPosAndRot();
    }
    return 1;
}

s32 daObjFl_Seesaw_c::InitResources() {
    mModel.SetFile(dExtSimpleModel_c::LoadFile(gFlShisoModelFile), 1, -1);
    UpdateModelTransform();
    UpdateClsnPosAndRot();
    KCL_File *kcl = dBgW_Kc::LoadFile(gFlShisoCollisionFile);
    mMeshCollider.SetFile(kcl, mClsnMat, FX32_CONST(1.0), mAngle.y, sFlShisoClpsBlock);
    mMeshCollider.SetBeforeClsnCallback(&dBgW::UpdatePosWithTransform);
    mSwingStep = -OBJ_FL_SEESAW_SWING_STEP;
    return 1;
}

daObjFl_Seesaw_c *daObjFl_Seesaw_c_classInit() {
    return new daObjFl_Seesaw_c();
}

ModelFile gFlShisoModelFile(ASSET_FL_SHISO_BMD);
ClsnFile gFlShisoCollisionFile(ASSET_FL_SHISO_KCL);

extern "C" SpawnInfo<daObjFl_Seesaw_c> g_profile_FL_SEESAW = {daObjFl_Seesaw_c_classInit,
                                                              77,
                                                              285,
                                                              0x00000002,
                                                              0x00000000,
                                                              0x00650000,
                                                              0x02000000,
                                                              0x00000000};
