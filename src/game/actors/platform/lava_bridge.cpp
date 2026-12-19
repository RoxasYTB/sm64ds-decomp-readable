#include "game/game_common.h"
#include "game/actors/platform/lava_bridge.h"
#include "game/actor/spawn_params.h"
#include "engine/file/shared_file_ref.h"
#include "audio/sound_player.h"
#include "engine/collision/terrain_world.h"
#include "engine/collision/terrain_mesh.h"
#include "engine/math/calc.h"
#include "engine/math/matrix_stack.h"
#include "audio/sound_ids.h"

#define OBJ_FL_LONDON_INIT_RESOURCES_COOLDOWN_FRAMES 15
#define OBJ_FL_LONDON_BEHAVIOR_COOLDOWN_FRAMES 15

struct CLPS_Block;

enum daObjFl_London_c_AssetId {
    ASSET_FL_LONDON_BMD = 0x05fd,
    ASSET_FL_LONDON_KCL = 0x05fe
};

extern ModelFile gFlLondonModelFile;
extern ClsnFile gFlLondonCollisionFile;
extern CLPS_Block sFlLondonClpsBlock;

daObjFl_London_c *daObjFl_London_c_classInit() {
    return new daObjFl_London_c();
}

extern "C" SpawnInfo<daObjFl_London_c> g_profile_FL_LONDON = {
    daObjFl_London_c_classInit,
    0x0049,
    0x0119,
    0x00000002,
    0x00100000,
    0x00300000,
    0x02000000,
    0x00000000,
};

s32 daObjFl_London_c::InitResources() {
    BMD_File *f = dExtSimpleModel_c::LoadFile(gFlLondonModelFile);
    mModel.SetFile(f, 1, -1);
    UpdateModelMatrix();
    UpdateClsnPosAndRot();
    KCL_File *k = dBgW_Kc::LoadFile(gFlLondonCollisionFile);
    mMeshCollider.SetFile(k, mClsnMat, FX32_CONST(1.0), mAngle.y, sFlLondonClpsBlock);
    mMeshCollider.SetBeforeClsnCallback(&dBgW::UpdatePosWithTransform);
    mFlag = 0;
    mCooldown = OBJ_FL_LONDON_INIT_RESOURCES_COOLDOWN_FRAMES;
    return 1;
}

s32 daObjFl_London_c::Behavior() {
    if (DecIfAbove0_Byte(&mCooldown) == 0) {
        if (mFlag == 0) {
            mPrevAngle.z -= DEG(1.40625);
            if (mPrevAngle.z <= -DEG(45)) {
                mPrevAngle.z = -DEG(45);
                mCooldown = OBJ_FL_LONDON_BEHAVIOR_COOLDOWN_FRAMES;
                mFlag = 1;
            }
        } else {
            mPrevAngle.z += DEG(1.40625);
            if (mPrevAngle.z >= 0) {
                mPrevAngle.z = 0;
                mCooldown = OBJ_FL_LONDON_BEHAVIOR_COOLDOWN_FRAMES;
                mFlag = 0;
            }
        }
    } else {
        if (mCooldown == 1) {
            if (mFlag == 0)
                Sound::PlayBank3(NCS_SE_SCT_OPENBRIDGE, mCamSpacePos);
            else
                Sound::PlayBank3(NCS_SE_SCT_CLOSEBRIDGE, mCamSpacePos);
        }
    }
    mAngle.z = mPrevAngle.z;
    UpdateModelMatrix();
    if (IsClsnInRange(0, 0))
        UpdateClsnPosAndRot();
    return 1;
}

s32 daObjFl_London_c::Render() {
    mModel.Render(0);
    return 1;
}

s32 daObjFl_London_c::CleanupResources() {
    if (mMeshCollider.IsEnabled()) {
        mMeshCollider.Disable();
    }
    gFlLondonModelFile.Release();
    gFlLondonCollisionFile.Release();
    return 1;
}

void daObjFl_London_c::UpdateModelMatrix() {
    Matrix4x3_FromRotationZXYExt(&mModel.mat4x3, mAngle.x, mAngle.y, mAngle.z);
    mModel.mat4x3.t.x = mPos.x >> 3;
    mModel.mat4x3.t.y = mPos.y >> 3;
    mModel.mat4x3.t.z = mPos.z >> 3;
}

ModelFile gFlLondonModelFile(ASSET_FL_LONDON_BMD);
ClsnFile gFlLondonCollisionFile(ASSET_FL_LONDON_KCL);
