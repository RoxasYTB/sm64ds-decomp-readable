enum d_a_obj_km1_kuruma_AssetId { ASSET_KM1_KURUMA_BMD = 0x0653, ASSET_KM1_KURUMA_KCL = 0x0654 };

#include "game/actors/platform/dark_world_rickshaw.h"
#include "game/actor/spawn_params.h"
#include "engine/file/shared_file_ref.h"

extern daObjKuruma_c::Resources sKm1KurumaResources;

extern struct CLPS_Block sObjKm1KurumaClps;

daObjKm1_Kuruma_c *daObjKm1_Kuruma_c_classInit() {
    return new daObjKm1_Kuruma_c();
}

extern "C" SpawnInfo<daObjKm1_Kuruma_c> g_profile_KM1_KURUMA = {
    daObjKm1_Kuruma_c_classInit,
    0x0088,
    0x00b1,
    2,
    0,
    0x00200000,
    0x01000000,
    0};

s32 daObjKm1_Kuruma_c::InitResources() {
    return InitResourcesFrom(&sKm1KurumaResources);
}

s32 daObjKm1_Kuruma_c::CleanupResources() {
    return CleanupResourcesFrom(&sKm1KurumaResources);
}

ModelFile gKm1KurumaModelFile(ASSET_KM1_KURUMA_BMD);
ClsnFile gKm1KurumaCollisionFile(ASSET_KM1_KURUMA_KCL);

daObjKuruma_c::Resources sKm1KurumaResources = {
    &gKm1KurumaModelFile,
    &gKm1KurumaCollisionFile,
    &sObjKm1KurumaClps,
};
