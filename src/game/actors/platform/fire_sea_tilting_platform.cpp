enum d_a_obj_km2_gura_AssetId { ASSET_KM2_GURA_BMD = 0x065f, ASSET_KM2_GURA_KCL = 0x0660 };

#include "game/actors/platform/fire_sea_tilting_platform.h"
#include "game/actor/spawn_params.h"
#include "engine/file/shared_file_ref.h"

#include "engine/file/resource_spec.h"

extern ModelFile gKm2GuraModelFile;
extern ClsnFile gKm2GuraCollisionFile;
extern CLPS_Block sObjKm2GuraClps;

extern "C" ResourceDescriptor sKm2GuraResources = {&gKm2GuraModelFile, &gKm2GuraCollisionFile,
                                                     &sObjKm2GuraClps};

daObjKm2_Gura_c *daObjKm2_Gura_c_classInit() {
    return new daObjKm2_Gura_c();
}

extern "C" SpawnInfo<daObjKm2_Gura_c> g_profile_KM2_GURA = {
    daObjKm2_Gura_c_classInit,
    0x008d,
    0x00d4,
    2,
    0x00120000,
    0x00200000,
    0x02000000,
    0,
};

s32 daObjKm2_Gura_c::InitResources() {
    return InitResourcesFrom(&sKm2GuraResources);
}

s32 daObjKm2_Gura_c::CleanupResources() {
    return CleanupResourcesFrom(&sKm2GuraResources);
}

ModelFile gKm2GuraModelFile(ASSET_KM2_GURA_BMD);
ClsnFile gKm2GuraCollisionFile(ASSET_KM2_GURA_KCL);
