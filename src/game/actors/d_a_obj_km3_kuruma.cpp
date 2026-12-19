enum d_a_obj_km3_kuruma_AssetId { ASSET_KM3_KURUMA_BMD = 0x067f, ASSET_KM3_KURUMA_KCL = 0x0680 };

#include "SharedFilePtr.h"
#include "CLPS.h"
#include "daObjKuruma_c.h"

extern ModelFile gKm3KurumaModelFile;
extern ClsnFile gKm3KurumaCollisionFile;

extern CLPS_Block gKm3KurumaClps;

daObjKuruma_c::Resources gKm3KurumaResources = {
    &gKm3KurumaModelFile, &gKm3KurumaCollisionFile,
    &gKm3KurumaClps};

#include "daObjKm3_Kuruma_c.h"
#include "SpawnInfo.h"

daObjKm3_Kuruma_c *daObjKm3_Kuruma_c_classInit() {
    return new daObjKm3_Kuruma_c();
}

extern "C" SpawnInfo<daObjKm3_Kuruma_c> g_profile_KM3_KURUMA = {
    daObjKm3_Kuruma_c_classInit,
    0x0097,
    0x00de,
    2,
    0,
    0x00200000,
    0x01000000,
    0};

s32 daObjKm3_Kuruma_c::InitResources() {
    return InitResourcesFrom(&gKm3KurumaResources);
}

s32 daObjKm3_Kuruma_c::CleanupResources() {
    return CleanupResourcesFrom(&gKm3KurumaResources);
}

ModelFile gKm3KurumaModelFile(ASSET_KM3_KURUMA_BMD);
ClsnFile gKm3KurumaCollisionFile(ASSET_KM3_KURUMA_KCL);
