enum daObjWlKoopaShutter_c_AssetId {
    ASSET_WL_KUPA_SHUTTER_BMD = 0x06d9,
    ASSET_WL_KUPA_SHUTTER_KCL = 0x06da
};

#include "engine/collision/surface_params.h"
#include "game/actor/spawn_params.h"
#include "game/actors/object/docks_bowser_shutter.h"
#include "engine/file/shared_file_ref.h"
#include "engine/save/save_section.h"

#define OBJ_WL_KOOPA_SHUTTER_CLSN_SCALE 0x199
#define OBJ_WL_KOOPA_SHUTTER_SAVE_FLAGS 0x204

extern ModelFile BowserShutter_ModelFile;
extern ClsnFile BowserShutter_ClsnFile;

extern CLPS_Block sObjWlKoopaShutterClps;

#pragma defer_codegen off

daObjWlKoopaShutter_c::~daObjWlKoopaShutter_c() {}

s32 daObjWlKoopaShutter_c::CleanupResources() {
    if (mMeshCollider.IsEnabled()) {
        mMeshCollider.Disable();
    }
    BowserShutter_ModelFile.Release();
    BowserShutter_ClsnFile.Release();
    return 1;
}

s32 daObjWlKoopaShutter_c::Render() {
    mModel.Render(0);
    return 1;
}

s32 daObjWlKoopaShutter_c::Behavior() {
    return 1;
}

s32 daObjWlKoopaShutter_c::InitResources() {
    BMD_File *m = dExtSimpleModel_c::LoadFile(BowserShutter_ModelFile);
    mModel.SetFile(m, 1, -1);
    UpdateModelPosAndRotY();
    UpdateClsnPosAndRot();
    {
        KCL_File *k = dBgW_Kc::LoadFile(BowserShutter_ClsnFile);
        mMeshCollider.SetFile(k, mClsnMat, OBJ_WL_KOOPA_SHUTTER_CLSN_SCALE, mAngle.y, sObjWlKoopaShutterClps);
    }
    if (gSaveBlock.file.flags1 & OBJ_WL_KOOPA_SHUTTER_SAVE_FLAGS)
        return 0;
    mMeshCollider.Enable(this);
    return 1;
}

daObjWlKoopaShutter_c *daObjWlKoopaShutter_c_classInit() {
    return new daObjWlKoopaShutter_c();
}

ModelFile BowserShutter_ModelFile(ASSET_WL_KUPA_SHUTTER_BMD);
ClsnFile BowserShutter_ClsnFile(ASSET_WL_KUPA_SHUTTER_KCL);

extern "C" SpawnInfo<daObjWlKoopaShutter_c> g_profile_WL_KOOPA_SHUTTER = {
    daObjWlKoopaShutter_c_classInit,
    91,
    252,
    0x00000000,
    0x00000000,
    0x00000000,
    0x00000000,
    0x00000000};
