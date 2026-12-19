enum d_a_obj_km3_kaitendai_AssetId {
    ASSET_KM3_KAITENDAI_BMD = 0x067d,
    ASSET_KM3_KAITENDAI_KCL = 0x067e
};

#include "engine/file/shared_file_ref.h"
#include "engine/collision/surface_params.h"

#include "engine/file/resource_spec.h"

extern ModelFile gKm3KaitendaiModelFile;
extern ClsnFile gKm3KaitendaiCollisionFile;

extern CLPS_Block gKm3KaitendaiClps;

ResourceDescriptor sKm3KaitendaiResources = {&gKm3KaitendaiModelFile, &gKm3KaitendaiCollisionFile,
                                          &gKm3KaitendaiClps};

#include "game/actors/platform/sky_rotating_platform.h"
#include "game/actor/spawn_params.h"

#define OBJ_KM3_KAITENDAI_VARIANT_MASK 0xff
s16 gKm3KaitendaiRotationIncrement = 312;
s16 gKm3KaitendaiAlternateRotationIncrement = 624;

daObjKm3_Kaitendai_c *daObjKm3_Kaitendai_c_classInit() {
    return new daObjKm3_Kaitendai_c();
}

extern "C" SpawnInfo<daObjKm3_Kaitendai_c> g_profile_KM3_KAITENDAI = {
    daObjKm3_Kaitendai_c_classInit,
    0x009c,
    0x00e3,
    2,
    0,
    0x00380000,
    0x02000000,
    0};

s32 daObjKm3_Kaitendai_c::InitResources() {
    s16 rotationIncrement = gKm3KaitendaiRotationIncrement;
    if ((param1 & OBJ_KM3_KAITENDAI_VARIANT_MASK) == 1)
        rotationIncrement = gKm3KaitendaiAlternateRotationIncrement;
    return InitResourcesFrom(&sKm3KaitendaiResources, rotationIncrement);
}

s32 daObjKm3_Kaitendai_c::CleanupResources() {
    return CleanupResourcesFrom(&sKm3KaitendaiResources);
}

ModelFile gKm3KaitendaiModelFile(ASSET_KM3_KAITENDAI_BMD);
ClsnFile gKm3KaitendaiCollisionFile(ASSET_KM3_KAITENDAI_KCL);
