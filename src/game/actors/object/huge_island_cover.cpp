enum d_a_obj_td_futa_AssetId { ASSET_TD_OBJ_FUTA_BMD = 0x06b5, ASSET_TD_OBJ_FUTA_KCL = 0x06b6 };

#include "game/actors/object/huge_island_cover.h"
#include "engine/file/shared_file_ref.h"
#include "game/stage/stage_events.h"
#include "game/actor/spawn_params.h"

#define OBJ_TD_FUTA_DRAIN_EVENT_BIT 0xe
#define OBJ_TD_FUTA_CLSN_SCALE 0x199

struct KCL_File;

extern ClsnFile gTdObjFutaCollisionFile;
extern ModelFile gTdObjFutaModelFile;
extern CLPS_Block sObjTdFutaClps;

daObjTdFuta_c *daObjTdFuta_c_classInit() {
    return new daObjTdFuta_c();
}

s32 daObjTdFuta_c::InitResources() {
    mModel.SetFile(dExtSimpleModel_c::LoadFile(gTdObjFutaModelFile), 1, -1);
    UpdateModelPosAndRotY();
    UpdateClsnPosAndRot();

    KCL_File *kcl = dBgW_Kc::LoadFile(gTdObjFutaCollisionFile);
    mMeshCollider.SetFile(kcl, mClsnMat, OBJ_TD_FUTA_CLSN_SCALE, mAngle.y, sObjTdFutaClps);

    return Event::GetBit(OBJ_TD_FUTA_DRAIN_EVENT_BIT) == 0;
}

s32 daObjTdFuta_c::Behavior() {
    IsClsnInRange(0, 0);
    return 1;
}

s32 daObjTdFuta_c::Render() {
    mModel.Render(0);
    return 1;
}

s32 daObjTdFuta_c::CleanupResources() {
    if (mMeshCollider.IsEnabled())
        mMeshCollider.Disable();

    gTdObjFutaModelFile.Release();
    gTdObjFutaCollisionFile.Release();
    return 1;
}

ModelFile gTdObjFutaModelFile(ASSET_TD_OBJ_FUTA_BMD);
ClsnFile gTdObjFutaCollisionFile(ASSET_TD_OBJ_FUTA_KCL);

extern "C" SpawnInfo<daObjTdFuta_c> g_profile_TD_FUTA = {
    daObjTdFuta_c_classInit, 106, 268, 0x00000006, 0x00064000, 0x000fa000, 0x00c80000, 0x00640000};
