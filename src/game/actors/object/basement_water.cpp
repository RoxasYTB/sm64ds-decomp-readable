#include "engine/collision/surface_params.h"
#include "game/actors/object/basement_water.h"
#include "engine/file/shared_file_ref.h"
#include "menu/hud/minimap.h"
#include "audio/sound_player.h"
#include "engine/save/save_section.h"

#define OBJ_C0_WATER_C0_WATER_POLYGON_ID 0x14

struct BMD_File;
#include "engine/animation/texture_srt_anim_file.h"
#include "audio/sound_ids.h"

struct KCL_File;

enum daObjC0Water_c_AssetId {
    ASSET_C0_WATER_BMD = 0x05ab,
    ASSET_C0_WATER_KCL = 0x05ac
};

extern ModelFile gC0WaterModelFile;
extern ClsnFile gC0WaterCollisionFile;

extern BTA_File sObjC0WaterTexAnim;
extern CLPS_Block sObjC0WaterClps;

extern int gWaterHeight;

daObjC0Water_c *daObjC0Water_c_classInit() {
    return new daObjC0Water_c();
}

int daObjC0Water_c::InitResources() {
    dExtSimpleModel_c::LoadFile(gC0WaterModelFile);
    dBgW_Kc::LoadFile(gC0WaterCollisionFile);
    mModel.SetFile((BMD_File *)gC0WaterModelFile.filePtr, 1, OBJ_C0_WATER_C0_WATER_POLYGON_ID);
    dExtAnmTexSRT_c::Prepare(*(BMD_File *)gC0WaterModelFile.filePtr, sObjC0WaterTexAnim);
    mTextureTransformer.SetFile(sObjC0WaterTexAnim, ANIM_LOOP, FX32_ONE, 0);
    UpdateModelPosAndRotY();
    UpdateClsnPosAndRot();
    mMeshCollider.SetFile((KCL_File *)gC0WaterCollisionFile.filePtr, mClsnMat, FX32_CONST(1.0), mAngle.y,
                          sObjC0WaterClps);
    mMeshCollider.Enable(this);
    mLoweredY = mPos.y - FX32_CONST(1200);
    if (gSaveBlock.file.flags2 & FILE_FLAGS2_BASEMENT_WATER_DRAINED) {
        mPos.y = mLoweredY;
    }
    return 1;
}

int daObjC0Water_c::Behavior() {
    if (mWasJustDrained != 0)
        Sound::PlaySecretSound(this, &mSoundTimer);
    if (mPos.y <= mLoweredY) {
        mPos.y = mLoweredY;
    } else if (gSaveBlock.file.flags2 & FILE_FLAGS2_BASEMENT_WATER_DRAINED) {
        mSoundID = Sound::PlayLong(mSoundID, NCS_SEQARC_SCENE, NCS_SE_SCL_WATERLEVEL_UPDOWN, mCamSpacePos, 0);
        mPos.y -= FX32_CONST(5);
        mWasJustDrained = 1;
        if (mPos.y <= mLoweredY) {
            mPos.y = mLoweredY;
            dMap_c::UpdateLevelSpecific();
        }
    }
    gWaterHeight = mPos.y;
    UpdateModelPosAndRotY();
    UpdateClsnPosAndRot();
    mTextureTransformer.speed = FX32_ONE;
    mTextureTransformer.Advance();
    return 1;
}

int daObjC0Water_c::Render() {
    mTextureTransformer.Update(mModel.data);
    mModel.Render(0);
    return 1;
}

int daObjC0Water_c::CleanupResources() {
    if (mMeshCollider.IsEnabled()) {
        mMeshCollider.Disable();
    }
    gC0WaterModelFile.Release();
    gC0WaterCollisionFile.Release();
    return 1;
}

ModelFile gC0WaterModelFile(ASSET_C0_WATER_BMD);
ClsnFile gC0WaterCollisionFile(ASSET_C0_WATER_KCL);

extern "C" {
u32 sC0WaterBssTail[4];
}
