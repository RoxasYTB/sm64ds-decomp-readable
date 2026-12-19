//cpp
/**
 * d_a_obj_c0_water.cpp
 * Object - Castle basement water
 *
 * ov012/daObjC0Water_c, 7 function(s).
 * RTTI _ZTI14daObjC0Water_c names daObjC0Water_c; _ZTS;
 * _ZTV address point _ZTV14daObjC0Water_c; g_profile_C0_WATER.
 * overlay_actors.md: ov012 BASEMENT_WATER(35). Ugly RTTI name is final.
 *
 * mwccarm emits ordinary text sections in reverse source order, so the
 * ROM-high factory is defined first. The inline destructor in
 * include/daObjC0Water_c.h emits the retail D1/D0 pair first and emits no
 * D2 body.
 *
 * Notes:
 * - dBgW_KcMbg::SetFile is a header member call; its scale is fx32, a
 *   plain s32 (notes/mwccarm-codegen.md 6az).
 * - Sound::PlayLong / Sound::PlaySecretSound come from Sound.h, which now
 *   declares both. The ROM mangle is RK7Vector3 (const Vector3 &); a pointer
 *   argument is byte-identical, so this caller alone does not prove the
 *   reference spelling -- the header's definition-side reading does.
 * - sObjC0WaterTexAnim / sObjC0WaterClps BTA / CLPS handles; this TU consumes
 *   them, overlay .data owns them. The gC0WaterCollisionFile / gC0WaterModelFile KCL / BMD
 *   handles are defined at the end of this file.
 * - gSaveBlock.file.flags2 & 0x80000 is the same group flag
 *   daObjC0_Switch_c::OnGroundPounded writes; this water drains when it is
 *   set. gWaterHeight is the arm9 water-height word this TU publishes.
 * - no daPly_c.h.
 * - homeless _ZN10dBgActor_cD2Ev from the inline dtor chain (deadstrip).
 */

#include "CLPS.h"
#include "daObjC0Water_c.h"
#include "SharedFilePtr.h"
#include "dMap_c.h"
#include "Sound.h"
#include "SaveBlock.h"

/* The last argument of each model's SetFile. */
#define OBJ_C0_WATER_C0_WATER_POLYGON_ID 0x14 /* SetFile: the model's polygon ID */

struct BMD_File;
#include "private/BTA_File.h"
#include "sound_data.h"

struct KCL_File;

/* Defined at the end of this file so the constructors do not enter .text. */
/* Runtime asset handles resolved through the overlay 0 file table. */
enum daObjC0Water_c_AssetId {
    ASSET_C0_WATER_BMD = 0x05ab,
    ASSET_C0_WATER_KCL = 0x05ac
};

extern ModelFile gC0WaterModelFile;
extern ClsnFile gC0WaterCollisionFile;
/* Stage data owned by d_s_map_ov012.c: the water texture animation and
 * collision properties. */
extern BTA_File sObjC0WaterTexAnim;
extern CLPS_Block sObjC0WaterClps;

extern int gWaterHeight;

/* Reconstructed source-style name; exact original SM64DS spelling is not
 * preserved. Historical alias: BasementWater_Spawn.
 *
 * Every instruction the cartridge has here falls out of the one `new`.
 * 832 = 0x340 is the class's own size, loaded into fBase_c's size_t
 * operator new; dBgActor_c's C2, this class's vptr store, and
 * dExtAnmTexSRT_c C1 on the member at 0x320 are the implicit
 * constructor. The null check is the one `new` itself emits. Declaring a
 * constructor of our own would emit a `bl` the factory does not have. */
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

/* Source order is construction order: model file 1451, collision file 1452.
 * __sinit_d_a_obj_c0_water.cpp emits both constructions and registers the
 * destructors; the registration nodes are compiler temporaries. */
ModelFile gC0WaterModelFile(ASSET_C0_WATER_BMD);
ClsnFile gC0WaterCollisionFile(ASSET_C0_WATER_KCL);

extern "C" {
u32 sC0WaterBssTail[4];
}
