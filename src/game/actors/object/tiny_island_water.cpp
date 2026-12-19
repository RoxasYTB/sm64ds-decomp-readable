#define OBJ_TT_WATER_POLYGON_ID 0x14
#define OBJ_TT_WATER_DRAIN_EVENT_BIT 0xe
enum daObjTtWater_c_AssetId { ASSET_TT_OBJ_WATER_BMD = 0x06c7, ASSET_TT_OBJ_WATER_KCL = 0x06c8 };

#include "game/actors/object/tiny_island_water.h"
#include "engine/file/shared_file_ref.h"
#include "menu/hud/minimap.h"
#include "audio/sound_player.h"
#include "game/stage/stage_events.h"
#include "audio/sound_ids.h"

extern ModelFile gTtObjWaterModelFile;
extern ClsnFile gTtObjWaterCollisionFile;

extern BTA_File sObjTtWaterTexAnim;
extern CLPS_Block sObjTtWaterClps;

#pragma defer_codegen off

daObjTtWater_c::~daObjTtWater_c() {}

int daObjTtWater_c::CleanupResources() {
    if (mMeshCollider.IsEnabled()) {
        mMeshCollider.Disable();
    }
    gTtObjWaterModelFile.Release();
    gTtObjWaterCollisionFile.Release();
    return 1;
}

int daObjTtWater_c::Render() {
    mTextureTransformer.Update(mModel.data);
    mModel.Render(0);
    return 1;
}

int daObjTtWater_c::Behavior() {
    if (Event::GetBit(OBJ_TT_WATER_DRAIN_EVENT_BIT)) {
        if (mPos.y <= mMinPosY) {
            if (Sound::PlaySecretSound(this, &mSoundTimer))
                MarkForDestruction();
        } else {
            mPos.y -= FX32_ONE;
            mSoundID = Sound::PlayLong(mSoundID, NCS_SEQARC_SCENE, NCS_SE_SCL_WATERLEVEL_UPDOWN, mCamSpacePos, 0);
            if (mPos.y <= mMinPosY) {
                mPos.y = mMinPosY;
                dMap_c::UpdateLevelSpecific();
            }
        }
    }
    mTextureTransformer.speed = FX32_ONE;
    mTextureTransformer.Advance();
    UpdateModelPosAndRotY();
    UpdateClsnPosAndRot();
    return 1;
}

int daObjTtWater_c::InitResources() {
    BMD_File *m = dExtSimpleModel_c::LoadFile(gTtObjWaterModelFile);
    mModel.SetFile(m, 1, OBJ_TT_WATER_POLYGON_ID);
    dExtAnmTexSRT_c::Prepare(*(BMD_File *)gTtObjWaterModelFile.filePtr, sObjTtWaterTexAnim);
    mTextureTransformer.SetFile(sObjTtWaterTexAnim, ANIM_LOOP, FX32_ONE, 0);
    UpdateModelPosAndRotY();
    UpdateClsnPosAndRot();
    KCL_File *mc = dBgW_Kc::LoadFile(gTtObjWaterCollisionFile);
    mMeshCollider.SetFile(mc, mClsnMat, FX32_CONST(1.0), mAngle.y, sObjTtWaterClps);
    mMeshCollider.Enable(this);
    mMinPosY = mPos.y - FX32_CONST(60);
    return Event::GetBit(OBJ_TT_WATER_DRAIN_EVENT_BIT) == 0;
}

daObjTtWater_c *daObjTtWater_c_classInit() {
    return new daObjTtWater_c();
}

ModelFile gTtObjWaterModelFile(ASSET_TT_OBJ_WATER_BMD);
ClsnFile gTtObjWaterCollisionFile(ASSET_TT_OBJ_WATER_KCL);
