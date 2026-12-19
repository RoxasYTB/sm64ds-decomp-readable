//cpp
/**
 * Tiny-Huge Island's drainable water pool (TT_WATER).
 *
 * Once event bit 0xe is set, Behavior sinks the surface one unit a
 * frame while looping the drain sound; at mMinPosY it plays the
 * secret jingle and destroys the actor when it finishes. InitResources
 * loads the model and collision files, prepares the texture
 * transformer, and records the drain floor from the spawn height.
 *
 * What stays:
 * - sObjTtWaterTexAnim (BTA) and sObjTtWaterClps (CLPS) are
 *   unnamed homes this TU feeds Prepare/SetFile.
 */

/* Runtime asset handles resolved through the overlay 0 file table. */
#define OBJ_TT_WATER_POLYGON_ID 0x14 /* SetFile: the model's polygon ID */
#define OBJ_TT_WATER_DRAIN_EVENT_BIT 0xe /* Event bit set when the drain lid (d_a_obj_tt_futa) is pounded off; the water and lid read it */
enum daObjTtWater_c_AssetId { ASSET_TT_OBJ_WATER_BMD = 0x06c7, ASSET_TT_OBJ_WATER_KCL = 0x06c8 };

#include "daObjTtWater_c.h"
#include "SharedFilePtr.h"
#include "dMap_c.h"
#include "Sound.h"
#include "Event.h"
#include "sound_data.h"

/* BSS file homes; Init loads them, Cleanup releases them. Defined at the
   end of this file so the constructors do not enter .text. */
extern ModelFile gTtObjWaterModelFile;
extern ClsnFile gTtObjWaterCollisionFile;

extern BTA_File sObjTtWaterTexAnim;
extern CLPS_Block sObjTtWaterClps;

/* Emission order is ROM order: the destructor pair must stay first.
 * Do not reorder. */
#pragma defer_codegen off

/* One out-of-line definition; mwccarm emits D1 and D0 from it, in that
 * order: its own vptr, then dBgActor_c's inlined, then dBgActor_c's
 * dExtSimpleModel_c and dBgW_KcMbg, then dActor_c. */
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

/* Reconstructed source-style name: SM64DS proves daObjTtWater_c through
 * RTTI, allocation size, vtable identity, and the TT_WATER registry
 * profile; later EAD lineage supplies classInit. Exact original spelling is
 * not preserved. Historical alias: TinyWater_Spawn. */
daObjTtWater_c *daObjTtWater_c_classInit() {
    return new daObjTtWater_c();
}

/* Source order is construction order: model file 1735, collision file 1736.
 * __sinit_d_a_obj_tt_water.cpp emits both constructions and registers the
 * destructors; the registration nodes are compiler temporaries. */
ModelFile gTtObjWaterModelFile(ASSET_TT_OBJ_WATER_BMD);
ClsnFile gTtObjWaterCollisionFile(ASSET_TT_OBJ_WATER_KCL);
