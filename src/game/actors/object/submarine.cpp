enum daObjWlSubmarine_c_AssetId {
    ASSET_WL_SUBMARINE_BMD = 0x06dc,
    ASSET_WL_SUBMARINE_KCL = 0x06dd
};

#include "engine/collision/surface_params.h"
#include "game/actor/spawn_params.h"
#include "game/actors/object/submarine.h"
#include "engine/file/shared_file_ref.h"
#include "engine/save/save_section.h"

#define OBJ_WL_SUBMARINE_CLSN_SCALE 0x199
#define OBJ_WL_SUBMARINE_SAVE_FLAGS 0x204

extern ModelFile Submarine_ModelFile;
extern ClsnFile Submarine_ClsnFile;

extern CLPS_Block64 sObjWlSubmarineClps;

#pragma defer_codegen off

daObjWlSubmarine_c::~daObjWlSubmarine_c() {}

s32 daObjWlSubmarine_c::CleanupResources() {
    if (mMeshCollider.IsEnabled()) {
        mMeshCollider.Disable();
    }
    Submarine_ModelFile.Release();
    Submarine_ClsnFile.Release();
    return 1;
}

s32 daObjWlSubmarine_c::Render() {
    mModel.Render(0);
    return 1;
}

s32 daObjWlSubmarine_c::InitResources() {
    BMD_File *m = dExtSimpleModel_c::LoadFile(Submarine_ModelFile);
    mModel.SetFile(m, 1, -1);
    UpdateModelPosAndRotY();
    UpdateClsnPosAndRot();
    {
        KCL_File *k = dBgW_Kc::LoadFile(Submarine_ClsnFile);
        mMeshCollider.SetFile(k, mClsnMat, OBJ_WL_SUBMARINE_CLSN_SCALE, mAngle.y,
                              *reinterpret_cast<CLPS_Block *>(&sObjWlSubmarineClps));
    }
    if (gSaveBlock.file.flags1 & OBJ_WL_SUBMARINE_SAVE_FLAGS)
        return 0;
    mMeshCollider.Enable(this);
    return 1;
}

daObjWlSubmarine_c *daObjWlSubmarine_c_classInit() {
    return new daObjWlSubmarine_c();
}

ModelFile Submarine_ModelFile(ASSET_WL_SUBMARINE_BMD);
ClsnFile Submarine_ClsnFile(ASSET_WL_SUBMARINE_KCL);

extern "C" SpawnInfo<daObjWlSubmarine_c> g_profile_WL_SUBMARINE = {daObjWlSubmarine_c_classInit,
                                                                   90,
                                                                   251,
                                                                   0x00000000,
                                                                   0x00000000,
                                                                   0x01000000,
                                                                   0x00000000,
                                                                   0x00000000};
