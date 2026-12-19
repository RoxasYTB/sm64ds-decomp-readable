enum d_a_obj_wc_obj07_AssetId { ASSET_WC_OBJ07_BMD = 0x06d7, ASSET_WC_OBJ07_KCL = 0x06d8 };

#include "game/actor/spawn_params.h"
#include "game/actors/platform/wet_dry_rotating_platform.h"
#include "engine/file/shared_file_ref.h"

#include "engine/file/resource_spec.h"

extern CLPS_Block sObjWcObj07Clps;

extern ModelFile gWcObj07ModelFile;
extern ClsnFile gWcObj07CollisionFile;

ResourceDescriptor sWcObj07Resources = {
    &gWcObj07ModelFile,
    &gWcObj07CollisionFile,
    &sObjWcObj07Clps,
};

s16 sWcObj07SpinStep[2] = {0x444};

daObjWc_Obj07_c *daObjWc_Obj07_c_classInit() {
    return new daObjWc_Obj07_c();
}

s32 daObjWc_Obj07_c::InitResources() {
    return InitResourcesFrom(&sWcObj07Resources, sWcObj07SpinStep[0]);
}

s32 daObjWc_Obj07_c::CleanupResources() {
    return CleanupResourcesFrom(&sWcObj07Resources);
}

ModelFile gWcObj07ModelFile(ASSET_WC_OBJ07_BMD);
ClsnFile gWcObj07CollisionFile(ASSET_WC_OBJ07_KCL);

extern "C" SpawnInfo<daObjWc_Obj07_c> g_profile_WC_UKISIMA = {
    daObjWc_Obj07_c_classInit, 94, 270, 0x00000002, 0x00000000, 0x00110000, 0x01c20000, 0x00640000};
