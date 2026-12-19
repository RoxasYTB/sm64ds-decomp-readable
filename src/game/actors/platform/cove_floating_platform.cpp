#include "game/actors/platform/cove_floating_platform.h"
#include "game/actor/spawn_params.h"
#include "engine/file/shared_file_ref.h"

extern "C" daObjFloatBoard_c_Resources sKiItaResources;

daObjKi_Ita_c *daObjKi_Ita_c_classInit() {
    return new daObjKi_Ita_c();
}

extern "C" SpawnInfo<daObjKi_Ita_c> g_profile_KI_ITA = {
    daObjKi_Ita_c_classInit,
    0x003c,
    0x00b8,
    2,
    0,
    0x00250000,
    0x02000000,
    0,
};

int daObjKi_Ita_c::InitResources() {
    return InitResourcesFrom(&sKiItaResources);
}

enum daObjKi_Ita_c_AssetId {
    ASSET_KI_ITA_BMD = 0x0641,
    ASSET_KI_ITA_KCL = 0x0642
};

ModelFile gKiItaModelFile(ASSET_KI_ITA_BMD);
ClsnFile gKiItaCollisionFile(ASSET_KI_ITA_KCL);

extern struct CLPS_Block sObjKiItaClps;
daObjFloatBoard_c_Resources sKiItaResources = {
    &gKiItaModelFile,
    &gKiItaCollisionFile,
    &sObjKiItaClps,
};
