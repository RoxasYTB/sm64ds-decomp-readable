enum d_a_obj_km2_ukishima_AssetId {
    ASSET_KM2_UKISHIMA_BMD = 0x066b,
    ASSET_KM2_UKISHIMA_KCL = 0x066c
};

#include "game/actors/platform/fire_sea_floating_floor.h"
#include "game/actor/spawn_params.h"
#include "engine/file/shared_file_ref.h"

extern ModelFile gKm2UkishimaModelFile;
extern ClsnFile gKm2UkishimaCollisionFile;
extern CLPS_Block sObjKm2UkishimaClps;

daObjUkiyuka_c::Resources sKm2UkishimaResources = {
    &gKm2UkishimaModelFile,
    &gKm2UkishimaCollisionFile,
    &sObjKm2UkishimaClps,
};

enum { kBobAmplitude = 0xf50 };

daObjKm2_Ukishima_c *daObjKm2_Ukishima_c_classInit() {
    return new daObjKm2_Ukishima_c();
}

extern "C" SpawnInfo<daObjKm2_Ukishima_c> g_profile_KM2_UKISHIMA = {
    daObjKm2_Ukishima_c_classInit,
    0x0091,
    0x00d8,
    2,
    0x00060000,
    0x01000000,
    0x02000000,
    0};

s32 daObjKm2_Ukishima_c::InitResources() {
    return InitResourcesFrom(&sKm2UkishimaResources, kBobAmplitude);
}

s32 daObjKm2_Ukishima_c::CleanupResources() {
    return CleanupResourcesFrom(&sKm2UkishimaResources);
}

ModelFile gKm2UkishimaModelFile(ASSET_KM2_UKISHIMA_BMD);
ClsnFile gKm2UkishimaCollisionFile(ASSET_KM2_UKISHIMA_KCL);
