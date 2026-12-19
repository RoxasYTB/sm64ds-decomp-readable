//cpp
/* Production translation unit for ov032/daObjTdWater_c, hand-curated.
 * 7 function(s).
 *
 * Huge water plane (profile HUGE_WATER / TD_WATER 107). ov032 also has
 * HUGE_COVER(106) / daObjTdFuta_c. RTTI _ZTI14daObjTdWater_c names
 * daObjTdWater_c; g_profile_TD_WATER is its registry profile.
 *
 * WHAT THE CARTRIDGE PROVES ABOUT THE NAME AND THE SHAPE:
 * _ZTS _ZTS14daObjTdWater_c "14daObjTdWater_c"
 * _ZTI _ZTI14daObjTdWater_c __si_class_type_info; +8 -> _ZTI10dBgActor_c
 * so the DIRECT base is
 *                           dBgActor_c and nothing else.
 * _ZTV _ZTV14daObjTdWater_c the ADDRESS POINT itself.
 *   size  0x334             the factory's own literal.
 *
 * FUNCTION ORDER IS DELIBERATELY THE REVERSE OF THE ROM'S -- mwccarm 2004/b56
 * emits one .text section per function in the REVERSE of source order, so the
 * highest-address ROM function is written FIRST here. Do not reorder. The
 * inline destructor in include/daObjTdWater_c.h emits the retail D1/D0 pair
 * first and emits no D2 body.
 *
 * What stays:
 * - gTdObjWaterModelFile / gTdObjWaterCollisionFile BMD / KCL handles live here; the BTA /
 *   CLPS stage data is in d_s_map_ov032.c.
 * - S14: g_profile_TD_WATER stays outside the licensed .text.
 * - no daPly_c.h / dCamera_c.h.
 */

/* Runtime asset handles resolved through the overlay 0 file table. */
enum d_a_obj_td_water_AssetId { ASSET_TD_OBJ_WATER_BMD = 0x06b7, ASSET_TD_OBJ_WATER_KCL = 0x06b8 };

#include "common.h"
#include "daObjTdWater_c.h"
#include "SharedFilePtr.h"
#include "dBgW.h"
#include "dBgW_Kc.h"
#include "Event.h"

#include "private/BTA_File.h"
#include "SpawnInfo.h"

/* The last argument of each model's SetFile. */
#define OBJ_TD_WATER_DRAIN_EVENT_BIT 0xe /* Event bit set when the drain lid (d_a_obj_tt_futa) is pounded off; the water and lid read it */
#define OBJ_TD_WATER_TD_OBJ_WATER_POLYGON_ID 0x14 /* SetFile: the model's polygon ID */

struct KCL_File;

extern ModelFile gTdObjWaterModelFile; /* the water model's BMD */
extern ClsnFile gTdObjWaterCollisionFile;  /* the collision KCL */

/* Stage data owned by d_s_map_ov032.c: the water's texture animation and
   its collision properties. */
extern BTA_File sObjTdWaterTexAnim;
extern CLPS_Block sObjTdWaterClps;

/* -------------------------------------------------------------------------- */
/* Reconstructed source-style name. Historical alias: HugeWater_Spawn.
 *
 * Every instruction the cartridge has here falls out of the one `new`.
 * daObjTdWater_c_classInit loads 820 = 0x334 -- the class's own size -- into the header's
 * inline operator new; dBgActor_c's C2, the derived vptr store, and
 * dExtAnmTexSRT_c at 0x320 are the implicit constructor. The null check
 * is the one `new` itself emits. */
daObjTdWater_c *daObjTdWater_c_classInit(void) {
    return new daObjTdWater_c();
}

s32 daObjTdWater_c::InitResources() {
    mModel.SetFile(dExtSimpleModel_c::LoadFile(gTdObjWaterModelFile), 1, OBJ_TD_WATER_TD_OBJ_WATER_POLYGON_ID);

    /* The BMD the SharedFilePtr is holding: the ROM re-reads it out of the
       descriptor rather than reusing LoadFile's return value. */
    dExtAnmTexSRT_c::Prepare(*(BMD_File *)gTdObjWaterModelFile.filePtr, sObjTdWaterTexAnim);
    mTextureTransformer.SetFile(sObjTdWaterTexAnim, ANIM_LOOP, FX32_ONE, 0);

    UpdateModelPosAndRotY();
    UpdateClsnPosAndRot();

    KCL_File *kcl = dBgW_Kc::LoadFile(gTdObjWaterCollisionFile);
    mMeshCollider.SetFile(kcl, mClsnMat, FX32_CONST(1.0), mAngle.y, sObjTdWaterClps);
    mMeshCollider.Enable(this);

    /* The water only survives the spawn while the level's event bit 0xe is
       clear -- returning 0 makes fBase_c drop the actor on the spot. */
    return Event::GetBit(OBJ_TD_WATER_DRAIN_EVENT_BIT) == 0;
}

s32 daObjTdWater_c::Behavior() {
    mTextureTransformer.speed = FX32_ONE;
    mTextureTransformer.Advance();

    UpdateModelPosAndRotY();
    UpdateClsnPosAndRot();
    return 1;
}

s32 daObjTdWater_c::Render() {
    mTextureTransformer.Update(mModel.data);
    mModel.Render(0);
    return 1;
}

s32 daObjTdWater_c::CleanupResources() {
    if (mMeshCollider.IsEnabled())
        mMeshCollider.Disable();

    gTdObjWaterModelFile.Release();
    gTdObjWaterCollisionFile.Release();
    return 1;
}

/* NOT WRITTEN HERE ON PURPOSE. The inline `~daObjTdWater_c() {}` in the
   header is the whole source of both variants: from an inline body mwcc emits
   D1 and then D0 -- the cartridge's own order -- and no leaf D2. Writing the
   body out of line here instead flips them to D0-before-D1 and the isolation
   step rejects the object.
 */

/* File-scope objects, in __sinit_d_a_obj_td_water.cpp construction order:
 * the ModelFile, then the ClsnFile. */
ModelFile gTdObjWaterModelFile(ASSET_TD_OBJ_WATER_BMD);
ClsnFile gTdObjWaterCollisionFile(ASSET_TD_OBJ_WATER_KCL);

extern "C" {
u32 sTdWaterBssTail[1];
}

extern "C" SpawnInfo<daObjTdWater_c> g_profile_TD_WATER = {
    daObjTdWater_c_classInit, 107, 269, 0x00000000, 0x00064000, 0x00258000, 0x01f40000, 0x00050000};

#pragma explicit_zero_data on
extern "C" u32 sTdWaterZeroData[7] = {0, 0, 0, 0, 0, 0, 0};
#pragma explicit_zero_data off
