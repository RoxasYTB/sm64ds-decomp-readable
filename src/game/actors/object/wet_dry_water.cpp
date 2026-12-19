enum d_a_obj_wc_mizu_AssetId { ASSET_WC_MIZU_BMD = 0x06ca, ASSET_WC_MIZU_KCL = 0x06cb };

#include "audio/sound_player.h"

#include "game/game_common.h"
#include "engine/math/matrix_stack.h"
#include "game/actors/object/wet_dry_water.h"
#include "engine/file/shared_file_ref.h"
#include "engine/collision/terrain_world.h"
#include "nitro/fx/fx_trigonometry.h"
#include "engine/animation/texture_srt_anim_file.h"
#include "audio/sound_ids.h"

struct BMD_File;
struct KCL_File;

u8 IsAreaShowing(int idx);

extern ModelFile daObjWc_Obj07_c_ModelFile;
extern ClsnFile daObjWc_Obj07_c_ClsnFile;
#define OBJ_WC_MIZU_LEVEL_COUNT 3
#define OBJ_WC_MIZU_WAVE_HEIGHT 15
extern const int sWcMizuWaterLevels[OBJ_WC_MIZU_LEVEL_COUNT] = {
    0x0002d000,
    0x003e8000,
    0x00abe000,
};
extern u8 gLevelEntryBand;
extern int gWaterHeight;

extern BTA_File sObjWcMizuTexAnim;
extern CLPS_Block sObjWcMizuClps;

daObjWc_Mizu_c *daObjWc_Mizu_c_classInit() {
    return new daObjWc_Mizu_c();
}

int daObjWc_Mizu_c::InitResources() {
    void *m;
    void *k;

    m = dExtSimpleModel_c::LoadFile(daObjWc_Obj07_c_ModelFile);
    mModel.SetFile((BMD_File *)m, 1, -1);
    dExtAnmTexSRT_c::Prepare(*(BMD_File *)daObjWc_Obj07_c_ModelFile.filePtr, sObjWcMizuTexAnim);
    mTextureTransformer.SetFile(sObjWcMizuTexAnim, ANIM_LOOP, FX32_ONE, 0);

    mUseSpawnPosY = (u8)(param1 & 1);
    if (mUseSpawnPosY == 0) {
        unsigned int idx = gLevelEntryBand;
        if (idx >= OBJ_WC_MIZU_LEVEL_COUNT)
            idx = OBJ_WC_MIZU_LEVEL_COUNT - 1;
        mPos.y = sWcMizuWaterLevels[idx];
    }
    mTargetPosY = mPos.y;
    gWaterHeight = mPos.y;

    UpdateModelPosAndRotY();
    UpdateClsnPosAndRot();

    k = dBgW_Kc::LoadFile(daObjWc_Obj07_c_ClsnFile);
    mMeshCollider.SetFile((KCL_File *)k, mClsnMat, FX32_CONST(1.0), mAngle.y, sObjWcMizuClps);
    mMeshCollider.Enable(this);

    mTrueAreaID = mAreaId;
    mAreaId = -1;
    mPhaseAngle = 0;

    return 1;
}

int daObjWc_Mizu_c::Behavior() {
    int t;

    mAreaId = -1;

    if (IsAreaShowing(mTrueAreaID) == 0) {
        mAreaId = mTrueAreaID;
        if (mMeshCollider.IsEnabled() != 0) {
            mMeshCollider.Disable();
        }
    } else {
        if (mMeshCollider.IsEnabled() == 0) {
            mMeshCollider.Enable(this);
        }
    }

    t = mTargetPosY;
    if (mPos.y != t) {
        if (mPos.y < t) {
            mPos.y += FX32_CONST(10);
            if (mPos.y > mTargetPosY)
                mPos.y = mTargetPosY;
        } else {
            mPos.y -= FX32_CONST(10);
            if (mPos.y < mTargetPosY)
                mPos.y = mTargetPosY;
        }
    }

    if (mPos.y != mPrevPos.y) {
        mSoundID = Sound::PlayLong(mSoundID, NCS_SEQARC_SCENE, NCS_SE_SCL_WATERLEVEL_UPDOWN, mCamSpacePos, 0);
    }

    mPhaseAngle += DEG(2.8125);
    mWaterHeight = FX_SinIdx((u16)mPhaseAngle >> 4) * OBJ_WC_MIZU_WAVE_HEIGHT + mPos.y;
    gWaterHeight = mWaterHeight;
    UpdateModelTransform();
    UpdateClsnTransform();
    mTextureTransformer.speed = FX32_ONE;
    mTextureTransformer.Advance();
    return 1;
}

int daObjWc_Mizu_c::Render() {
    mTextureTransformer.Update(mModel.data);
    mModel.Render(0);
    return 1;
}

int daObjWc_Mizu_c::CleanupResources() {
    if (mMeshCollider.IsEnabled()) {
        mMeshCollider.Disable();
    }
    daObjWc_Obj07_c_ModelFile.Release();
    daObjWc_Obj07_c_ClsnFile.Release();
    return 1;
}

void daObjWc_Mizu_c::UpdateModelTransform() {
    Matrix4x3_FromTranslation(&mModel.mat4x3, mPos.x >> 3, mWaterHeight >> 3, mPos.z >> 3);
}

void daObjWc_Mizu_c::UpdateClsnTransform() {
    mClsnMat = mModel.mat4x3;
    mClsnMat.t.x = mPos.x;
    mClsnMat.t.y = mWaterHeight;
    mClsnMat.t.z = mPos.z;
    mMeshCollider.Transform(mClsnMat, mAngle.y);
}

ModelFile daObjWc_Obj07_c_ModelFile(ASSET_WC_MIZU_BMD);
ClsnFile daObjWc_Obj07_c_ClsnFile(ASSET_WC_MIZU_KCL);
