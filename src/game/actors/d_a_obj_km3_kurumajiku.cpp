enum d_a_obj_km3_kurumajiku_AssetId {
    ASSET_KM3_KURUMAJIKU_BMD = 0x0681,
    ASSET_KM3_KURUMAJIKU_KCL = 0x0682
};

#include "SharedFilePtr.h"
#include "CLPS.h"
#include "daObjKurumajiku_c.h"

extern ModelFile gKm3KurumajikuModelFile;
extern ClsnFile gKm3KurumajikuCollisionFile;
extern CLPS_Block gKm3KurumajikuClps;

daObjKurumajiku_c::Resources gKm3KurumajikuResources = {
    &gKm3KurumajikuModelFile, &gKm3KurumajikuCollisionFile,
    &gKm3KurumajikuClps};

#include "daObjKm3_Kurumajiku_c.h"
#include "SpawnInfo.h"

enum { kCartActorId = 0x97 };

daObjKm3_Kurumajiku_c *daObjKm3_Kurumajiku_c_classInit() {
    return new daObjKm3_Kurumajiku_c();
}

extern "C" SpawnInfo<daObjKm3_Kurumajiku_c> g_profile_KM3_KURUMAJIKU = {
    daObjKm3_Kurumajiku_c_classInit,
    0x0098,
    0x00df,
    2,
    0,
    0x00300000,
    0x01000000,
    0};

s32 daObjKm3_Kurumajiku_c::InitResources() {
    return InitResourcesFrom(&gKm3KurumajikuResources, kCartActorId);
}

s32 daObjKm3_Kurumajiku_c::CleanupResources() {
    return CleanupResourcesFrom(&gKm3KurumajikuResources);
}

ModelFile gKm3KurumajikuModelFile(ASSET_KM3_KURUMAJIKU_BMD);
ClsnFile gKm3KurumajikuCollisionFile(ASSET_KM3_KURUMAJIKU_KCL);
