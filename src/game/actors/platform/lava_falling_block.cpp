#include "game/actor/spawn_params.h"
#include "game/actors/platform/lava_falling_block.h"
#include "engine/file/shared_file_ref.h"

struct CLPS_Block;

#include "engine/file/resource_spec.h"

extern "C" ResourceDescriptor sFlFallBlockResources;
extern CLPS_Block sFlFallBlockClpsBlock;

daObjFl_Fall_Block_c *daObjFl_Fall_Block_c_classInit() {
    return new daObjFl_Fall_Block_c();
}

int daObjFl_Fall_Block_c::InitResources() {
    return InitResourcesFrom(&sFlFallBlockResources);
}

int daObjFl_Fall_Block_c::CleanupResources() {
    return CleanupResourcesFrom(&sFlFallBlockResources);
}

enum daObjFl_Fall_Block_c_AssetId {
    ASSET_FL_KUZURE_BMD = 0x05f9,
    ASSET_FL_KUZURE_KCL = 0x05fa
};

ModelFile gFlKuzureModelFile(ASSET_FL_KUZURE_BMD);
ClsnFile gFlKuzureCollisionFile(ASSET_FL_KUZURE_KCL);
ResourceDescriptor sFlFallBlockResources = {
    &gFlKuzureModelFile,
    &gFlKuzureCollisionFile,
    &sFlFallBlockClpsBlock,
};

extern "C" SpawnInfo<daObjFl_Fall_Block_c> g_profile_FL_KUZURE = {daObjFl_Fall_Block_c_classInit,
                                                                  83,
                                                                  291,
                                                                  0x00000002,
                                                                  0x00060000,
                                                                  0x00150000,
                                                                  0x01000000,
                                                                  0x00000000};
