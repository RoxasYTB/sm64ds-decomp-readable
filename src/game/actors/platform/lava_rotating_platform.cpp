enum daObjFl_Koma_D_c_AssetId { ASSET_FL_KOMA_D_BMD = 0x05f5, ASSET_FL_KOMA_D_KCL = 0x05f6 };

#pragma defer_codegen off

#include "game/actor/spawn_params.h"
#include "game/actors/platform/lava_rotating_platform.h"
#include "engine/file/shared_file_ref.h"

#include "engine/file/resource_spec.h"

extern "C" ResourceDescriptor sFlKomaDResources;

daObjFl_Koma_D_c::~daObjFl_Koma_D_c() {}

int daObjFl_Koma_D_c::CleanupResources() {
    return CleanupResourcesFrom(&sFlKomaDResources);
}

int daObjFl_Koma_D_c::InitResources() {
    return InitResourcesFrom(&sFlKomaDResources, DEG(1.40625)) ;
}

daObjFl_Koma_D_c *daObjFl_Koma_D_c_classInit(void) {
    return new daObjFl_Koma_D_c;
}

ModelFile gFlKomaDModelFile(ASSET_FL_KOMA_D_BMD);
ClsnFile gFlKomaDCollisionFile(ASSET_FL_KOMA_D_KCL);

extern CLPS_Block sFlKomaDClpsBlock;

ResourceDescriptor sFlKomaDResources = {
    &gFlKomaDModelFile,
    &gFlKomaDCollisionFile,
    &sFlKomaDClpsBlock,
};

extern "C" SpawnInfo<daObjFl_Koma_D_c> g_profile_FL_KOMA_D = {daObjFl_Koma_D_c_classInit,
                                                              80,
                                                              288,
                                                              0x00000002,
                                                              0x00060000,
                                                              0x00380000,
                                                              0x02000000,
                                                              0x00000000};
