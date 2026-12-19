enum d_a_obj_td_water_AssetId { ASSET_TD_OBJ_WATER_BMD = 0x06b7, ASSET_TD_OBJ_WATER_KCL = 0x06b8 };

#include "game/game_common.h"
#include "game/actors/object/huge_island_water.h"
#include "engine/file/shared_file_ref.h"
#include "engine/collision/terrain_world.h"
#include "engine/collision/terrain_mesh.h"
#include "game/stage/stage_events.h"

#include "engine/animation/texture_srt_anim_file.h"
#include "game/actor/spawn_params.h"

#define OBJ_TD_WATER_DRAIN_EVENT_BIT 0xe
#define OBJ_TD_WATER_TD_OBJ_WATER_POLYGON_ID 0x14

struct KCL_File;

extern ModelFile gTdObjWaterModelFile;
extern ClsnFile gTdObjWaterCollisionFile;

extern BTA_File sObjTdWaterTexAnim;
extern CLPS_Block sObjTdWaterClps;

daObjTdWater_c *daObjTdWater_c_classInit(void) {
    return new daObjTdWater_c();
}

s32 daObjTdWater_c::InitResources() {
    mModel.SetFile(dExtSimpleModel_c::LoadFile(gTdObjWaterModelFile), 1, OBJ_TD_WATER_TD_OBJ_WATER_POLYGON_ID);

    dExtAnmTexSRT_c::Prepare(*(BMD_File *)gTdObjWaterModelFile.filePtr, sObjTdWaterTexAnim);
    mTextureTransformer.SetFile(sObjTdWaterTexAnim, ANIM_LOOP, FX32_ONE, 0);

    UpdateModelPosAndRotY();
    UpdateClsnPosAndRot();

    KCL_File *kcl = dBgW_Kc::LoadFile(gTdObjWaterCollisionFile);
    mMeshCollider.SetFile(kcl, mClsnMat, FX32_CONST(1.0), mAngle.y, sObjTdWaterClps);
    mMeshCollider.Enable(this);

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
