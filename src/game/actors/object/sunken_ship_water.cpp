enum d_a_obj_ks_water_AssetId { ASSET_KS_MIZU_BMD = 0x0689, ASSET_KS_MIZU_KCL = 0x068a };

#include "audio/sound_player.h"

#include "game/actors/object/sunken_ship_water.h"
#include "engine/file/shared_file_ref.h"
#include "game/actors/object/treasure_chest.h"
#include "engine/animation/texture_srt_anim_file.h"
#include "audio/sound_ids.h"

#define OBJ_KS_WATER_TBOX_STATE_OPEN 2
enum d_a_obj_ks_water_ActorId {
    ACTOR_TREASURE_BOX = 13,
};

struct BMD_File;
struct KCL_File;

extern ClsnFile gKsMizuCollisionFile;
extern ModelFile gKsMizuModelFile;

extern BTA_File sObjKsWaterTexAnim;
extern CLPS_Block sObjKsWaterClps;

daObjKsWater_c *daObjKsWater_c_classInit() {
    return new daObjKsWater_c();
}

int daObjKsWater_c::InitResources() {
    mModel.SetFile(dExtSimpleModel_c::LoadFile(gKsMizuModelFile), 1, -1);
    dExtAnmTexSRT_c::Prepare(*(BMD_File *)gKsMizuModelFile.filePtr, sObjKsWaterTexAnim);
    mTextureTransformer.SetFile(sObjKsWaterTexAnim, ANIM_LOOP, FX32_ONE, 0);
    UpdateModelPosAndRotY();
    UpdateClsnPosAndRot();
    mMeshCollider.SetFile(dBgW_Kc::LoadFile(gKsMizuCollisionFile), mClsnMat, FX32_CONST(1.0), mAngle.y,
                          sObjKsWaterClps);
    mMeshCollider.Enable(this);
    mOriginalPosY = mPos.y;
    return 1;
}

int daObjKsWater_c::Behavior() {
    if (mChestsOpen == 0) {
        int ok = 1;
        dActor_c *p = dActor_c::FindWithActorID(ACTOR_TREASURE_BOX, 0);
        while (p != 0) {
            int state = ((daObjTbox_c *)p)->mState;
            int cond = 1;
            if (state != 1) {
                if (state != OBJ_KS_WATER_TBOX_STATE_OPEN)
                    cond = 0;
            }
            if (cond == 0)
                ok = 0;
            p = dActor_c::FindWithActorID(ACTOR_TREASURE_BOX, p);
        }
        if (ok != 0)
            mChestsOpen = 1;
    } else {
        int d = mOriginalPosY - mPos.y;
        if (d < 0)
            d = -d;
        if (d < FX32_CONST(2350)) {
            mSoundID = Sound::PlayLong(mSoundID, NCS_SEQARC_SCENE, NCS_SE_SCL_WATERLEVEL_UPDOWN, mCamSpacePos, 0);
            mPos.y -= FX32_CONST(5);
        }
    }
    mTextureTransformer.speed = FX32_ONE;
    mTextureTransformer.Advance();
    UpdateModelPosAndRotY();
    UpdateClsnPosAndRot();
    return 1;
}

int daObjKsWater_c::Render() {
    mTextureTransformer.Update(mModel.data);
    mModel.Render(0);
    return 1;
}

int daObjKsWater_c::CleanupResources() {
    if (mMeshCollider.IsEnabled()) {
        mMeshCollider.Disable();
    }
    gKsMizuModelFile.Release();
    gKsMizuCollisionFile.Release();
    return 1;
}

ModelFile gKsMizuModelFile(ASSET_KS_MIZU_BMD);
ClsnFile gKsMizuCollisionFile(ASSET_KS_MIZU_KCL);
