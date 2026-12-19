enum d_a_obj_rc_hane_AssetId { ASSET_RC_HANE_BMD = 0x06a6 };

#include "game/actor/spawn_params.h"
#include "game/game_common.h"
#include "game/actors/platform/ship_wing.h"
#include "engine/model/model_simple.h"
#include "engine/file/shared_file_ref.h"
#include "audio/sound_player.h"
#include "engine/math/matrix_stack.h"
#include "engine/math/calc.h"
#include "nitro/fx/fx_trigonometry.h"
#include "audio/sound_ids.h"

#define OBJ_RC_HANE_POS_SHIFT 3

#define OBJ_RC_HANE_MIRROR_PITCH 0x2400
#define OBJ_RC_HANE_YAW_SWING 0x2000
#define OBJ_RC_HANE_PITCH_SWING 0x800
#define OBJ_RC_HANE_SOUND_FRAMES 64

extern ModelFile gRcHaneModelFile;

daObjRc_Hane_c *daObjRc_Hane_c_classInit() {
    return new daObjRc_Hane_c();
}

s32 daObjRc_Hane_c::InitResources() {
    BMD_File *file = dExtSimpleModel_c::LoadFile(gRcHaneModelFile);
    mModel.SetFile(file, 1, -1);

    mReverseMotion = param1 & 1;
    mPlaySound = (param1 >> 8) & 1;
    if (mReverseMotion != 0) {
        mAngle.x += OBJ_RC_HANE_MIRROR_PITCH;
        mAngle.y += DEG(180);
        mAngle.z += DEG(180);
    }

    mBaseAngleX = mAngle.x;
    mBaseAngleY = mAngle.y;
    mBaseAngleZ = mAngle.z;
    mFrame = 0;
    return 1;
}

s32 daObjRc_Hane_c::Behavior() {
    s16 a = mFrame << 10;
    if (mReverseMotion == 0) {
        mAngle.y = mBaseAngleY + FX_MUL(FX_SinIdx((u16)a >> 4), OBJ_RC_HANE_YAW_SWING);
        mAngle.x = mBaseAngleX + FX_MUL(FX_CosIdx((u16)a >> 4), OBJ_RC_HANE_PITCH_SWING);
    } else {
        mAngle.y = mBaseAngleY - FX_MUL(FX_SinIdx((u16)a >> 4), OBJ_RC_HANE_YAW_SWING);
        mAngle.x = mBaseAngleX + FX_MUL(FX_CosIdx((u16)a >> 4), OBJ_RC_HANE_PITCH_SWING);
    }

    mFrame++;

    if (mPlaySound != 0) {
        if (mFrame == OBJ_RC_HANE_SOUND_FRAMES) {
            Sound::PlayBank3(NCS_SE_SCT_SHIP_ROW, mCamSpacePos);
            mFrame = 0;
        }
    }

    UpdateModelTransform();
    return 1;
}

s32 daObjRc_Hane_c::Render() {
    mModel.Render(0);
    return 1;
}

void daObjRc_Hane_c::UpdateModelTransform() {
    Vector3 v;

    Vec3_Asr(&v, &mPos, OBJ_RC_HANE_POS_SHIFT);
    Matrix4x3_FromTranslation(&gScratchMtx, v.x, v.y, v.z);

    Matrix4x3_ApplyInPlaceToRotationY(&gScratchMtx, mAngle.y);
    Matrix4x3_ApplyInPlaceToRotationX(&gScratchMtx, mAngle.x);
    Matrix4x3_ApplyInPlaceToRotationZ(&gScratchMtx, mAngle.z);

    mModel.mat4x3 = gScratchMtx;
}

s32 daObjRc_Hane_c::CleanupResources() {
    gRcHaneModelFile.Release();
    return 1;
}

ModelFile gRcHaneModelFile(ASSET_RC_HANE_BMD);

extern "C" SpawnInfo<daObjRc_Hane_c> g_profile_RC_HANE = {
    daObjRc_Hane_c_classInit, 125, 255, 0x00000002, 0x00000000, 0x001f4000, 0x01f40000, 0x01f40000};
