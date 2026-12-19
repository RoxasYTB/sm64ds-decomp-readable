enum d_a_obj_mc_metalnet_AssetId { ASSET_MC_METALNET_BMD = 0x0691, ASSET_MC_METALNET_KCL = 0x0692 };

#include "engine/collision/surface_params.h"
#include "game/game_mode.h"
#include "game/actors/object/castle_metal_net.h"
#include "engine/file/shared_file_ref.h"
#include "engine/save/save_section.h"
#include "game/actor/spawn_params.h"

#define OBJ_MC_METALNET_VARIANT_MASK 0xff
#define OBJ_MC_METALNET_WATER_VARIANT 0xff
#define OBJ_MC_METALNET_STARS_TO_REMOVE 150
extern CLPS_Block sObjMcMetalnetClps;

extern ModelFile gMcMetalnetModelFile;
extern ClsnFile gMcMetalnetCollisionFile;

extern unsigned char gGameMode;

unsigned char NumStars(void);

static inline int IsVsMode(void) {
    return gGameMode == GAME_MODE_VS;
}

daObjMc_Metalnet_c *daObjMc_Metalnet_c_classInit(void) {
    return new daObjMc_Metalnet_c();
}

s32 daObjMc_Metalnet_c::InitResources() {
    mModel.SetFile(dExtSimpleModel_c::LoadFile(gMcMetalnetModelFile), 1, -1);
    UpdateModelPosAndRotY();
    UpdateClsnPosAndRot();

    KCL_File *kcl = dBgW_Kc::LoadFile(gMcMetalnetCollisionFile);
    mMeshCollider.SetFile(kcl, mClsnMat, FX32_CONST(1.0), mAngle.y, sObjMcMetalnetClps);

    if ((param1 & OBJ_MC_METALNET_VARIANT_MASK) == OBJ_MC_METALNET_WATER_VARIANT) {
        if (!IsVsMode() && (gSaveBlock.file.flags2 & FILE_FLAGS2_BASEMENT_WATER_DRAINED) != 0)
            return 0;
    } else {
        if (!IsVsMode() && NumStars() >= OBJ_MC_METALNET_STARS_TO_REMOVE)
            return 0;
    }
    return 1;
}

s32 daObjMc_Metalnet_c::Behavior() {
    UpdateModelPosAndRotY();
    UpdateClsnPosAndRot();

    if (IsVsMode()) {
        if (mMeshCollider.IsEnabled() == 0)
            mMeshCollider.Enable(this);
    } else {
        IsClsnInRange(0, 0);
    }
    return 1;
}

s32 daObjMc_Metalnet_c::Render() {
    mModel.Render(0);
    return 1;
}

void daObjMc_Metalnet_c::OnPendingDestroy() {}

s32 daObjMc_Metalnet_c::CleanupResources() {
    if (mMeshCollider.IsEnabled())
        mMeshCollider.Disable();

    gMcMetalnetModelFile.Release();
    gMcMetalnetCollisionFile.Release();
    return 1;
}

ModelFile gMcMetalnetModelFile(ASSET_MC_METALNET_BMD);
ClsnFile gMcMetalnetCollisionFile(ASSET_MC_METALNET_KCL);

extern "C" SpawnInfo<daObjMc_Metalnet_c> g_profile_MC_METALNET = {daObjMc_Metalnet_c_classInit,
                                                                  339,
                                                                  339,
                                                                  0x00000002,
                                                                  0x00000000,
                                                                  0x00500000,
                                                                  0x01000000,
                                                                  0x00000000};
