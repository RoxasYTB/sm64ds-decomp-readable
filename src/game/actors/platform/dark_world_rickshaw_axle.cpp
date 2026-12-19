enum d_a_obj_km1_kurumajiku_AssetId {
    ASSET_KM1_KURUMAJIKU_BMD = 0x0655,
    ASSET_KM1_KURUMAJIKU_KCL = 0x0656
};

#include "game/actors/platform/dark_world_rickshaw_axle.h"
#include "game/actor/spawn_params.h"
#include "engine/file/shared_file_ref.h"

extern daObjKurumajiku_c::Resources sKm1KurumajikuResources;

extern CLPS_Block sObjKm1KurumajikuClps;

enum { kCartActorId = 0x88 };

daObjKm1_Kurumajiku_c *daObjKm1_Kurumajiku_c_classInit() {
    return new daObjKm1_Kurumajiku_c();
}

extern "C" SpawnInfo<daObjKm1_Kurumajiku_c> g_profile_KM1_KURUMAJIKU = {
    daObjKm1_Kurumajiku_c_classInit,
    0x0089,
    0x00b2,
    2,
    0,
    0x00300000,
    0x01000000,
    0};

s32 daObjKm1_Kurumajiku_c::InitResources() {
    return InitResourcesFrom(&sKm1KurumajikuResources, kCartActorId);
}

s32 daObjKm1_Kurumajiku_c::CleanupResources() {
    return CleanupResourcesFrom(&sKm1KurumajikuResources);
}

ModelFile gKm1KurumajikuModelFile(ASSET_KM1_KURUMAJIKU_BMD);
ClsnFile gKm1KurumajikuCollisionFile(ASSET_KM1_KURUMAJIKU_KCL);

daObjKurumajiku_c::Resources sKm1KurumajikuResources = {
    &gKm1KurumajikuModelFile,
    &gKm1KurumajikuCollisionFile,
    &sObjKm1KurumajikuClps,
};
