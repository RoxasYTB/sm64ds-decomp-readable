enum d_a_obj_bk_ukisima_AssetId { ASSET_BK_UKISIMA_BMD = 0x05a1, ASSET_BK_UKISIMA_KCL = 0x05a2 };

#include "game/actor/spawn_params.h"
#include "game/actors/platform/fortress_rotating_platform.h"
#include "engine/file/shared_file_ref.h"

#include "engine/file/resource_spec.h"

s16 sBkUkisimaSpinStep = 0x80;
extern ResourceDescriptor sBkUkisimaResources;
extern struct CLPS_Block sObjBkUkisimaClps;

daObjBk_Ukisima_c *daObjBk_Ukisima_c_classInit() {
    return new daObjBk_Ukisima_c();
}

s32 daObjBk_Ukisima_c::InitResources() {
    return InitResourcesFrom(&sBkUkisimaResources, sBkUkisimaSpinStep);
}

s32 daObjBk_Ukisima_c::CleanupResources() {
    return CleanupResourcesFrom(&sBkUkisimaResources);
}

ModelFile gBkUkisimaModelFile(ASSET_BK_UKISIMA_BMD);
ClsnFile gBkUkisimaCollisionFile(ASSET_BK_UKISIMA_KCL);

ResourceDescriptor sBkUkisimaResources = {
    &gBkUkisimaModelFile,
    &gBkUkisimaCollisionFile,
    &sObjBkUkisimaClps,
};

extern "C" SpawnInfo<daObjBk_Ukisima_c> g_profile_BK_UKISIMA = {daObjBk_Ukisima_c_classInit,
                                                                50,
                                                                203,
                                                                0x00000002,
                                                                0x003e8000,
                                                                0x007d0000,
                                                                0x02000000,
                                                                0x00cd0000};
