enum daKpa2Bg_c_AssetId { ASSET_KB2_STAGE_BMD = 0x0623, ASSET_KB2_STAGE_KCL = 0x0624 };

#pragma defer_codegen off

#include "game/game_common.h"
#include "game/actors/boss/bowser_fire_sea_arena.h"
#include "engine/file/shared_file_ref.h"
#include "game/actor/spawn_params.h"
#include "engine/collision/terrain_world.h"
#include "engine/math/matrix_stack.h"
#include "engine/math/calc.h"
#include "audio/sound_ids.h"

#define KPA2_BG_POS_SHIFT 3

struct CLPS_Block;

extern ModelFile daKpa2Bg_c_ModelFile;
extern ClsnFile daKpa2Bg_c_ClsnFile;
extern CLPS_Block sKpa2BgClps;

int Sound_PlayIfNotActive(int handle, int a, int b, short c);

daKpa2Bg_c::~daKpa2Bg_c() {}

void daKpa2Bg_c::PlayTiltSound() {
    mSoundHandle = Sound_PlayIfNotActive(mSoundHandle, NCS_SEQARC_SCENE, NCS_SE_SCL_STAGE_SLOPE, 0);
}

void daKpa2Bg_c::UpdateClsnMatrix() {
    Matrix4x3_FromTranslation(&gScratchMtx, mPos.x, mPos.y, mPos.z);
    Matrix4x3_ApplyInPlaceToRotationX(&gScratchMtx, mAngle.x);
    Matrix4x3_ApplyInPlaceToRotationZ(&gScratchMtx, mAngle.z);
    mClsnMat = gScratchMtx;
    mMovingMeshCollider2.Transform(mClsnMat, mAngle.y);
}

void daKpa2Bg_c::UpdateModelMatrix() {
    Vector3 pos;
    Vec3_Asr(&pos, &mPos, KPA2_BG_POS_SHIFT);
    Matrix4x3_FromTranslation(&gScratchMtx, pos.x, pos.y, pos.z);
    Matrix4x3_ApplyInPlaceToRotationX(&gScratchMtx, mAngle.x);
    Matrix4x3_ApplyInPlaceToRotationZ(&gScratchMtx, mAngle.z);
    mModel2.mat4x3 = gScratchMtx;
}

s32 daKpa2Bg_c::CleanupResources() {
    if (mMovingMeshCollider2.IsEnabled()) {
        mMovingMeshCollider2.Disable();
    }
    daKpa2Bg_c_ModelFile.Release();
    daKpa2Bg_c_ClsnFile.Release();
    return 1;
}

s32 daKpa2Bg_c::Render() {
    mModel2.Render(0);
    return 1;
}

s32 daKpa2Bg_c::Behavior() {
    mAngle.x += mAngleXSpeed;
    mAngle.y += mAngleYSpeed;
    mAngle.z += mAngleZSpeed;

    UpdateModelMatrix();
    UpdateClsnMatrix();
    return 1;
}

int daKpa2Bg_c::InitResources() {
    mModel2.SetFile(dExtSimpleModel_c::LoadFile(daKpa2Bg_c_ModelFile), 1, -1);
    UpdateClsnMatrix();
    mMovingMeshCollider2.SetFile(dBgW_Kc::LoadFile(daKpa2Bg_c_ClsnFile), mClsnMat, FX32_CONST(1.0), mAngle.y,
                                 *(&sKpa2BgClps));
    mMovingMeshCollider2.SetBeforeClsnCallback(&dBgW::UpdatePosAndAngs);
    mMovingMeshCollider2.Enable(this);
    mAngleXSpeed = 0;
    mAngleYSpeed = 0;
    mAngleZSpeed = 0;
    mSoundHandle = 0;
    return 1;
}

daKpa2Bg_c *daKpa2Bg_c_classInit(void) {
    return new daKpa2Bg_c;
}

extern "C" SpawnInfo<daKpa2Bg_c> g_profile_KOOPA2BG = {
    daKpa2Bg_c_classInit, 0x00a6, 0x0091, 0, 0, 0x01388000, 0x01388000, 0x01388000};

ModelFile daKpa2Bg_c_ModelFile(ASSET_KB2_STAGE_BMD);
ClsnFile daKpa2Bg_c_ClsnFile(ASSET_KB2_STAGE_KCL);
