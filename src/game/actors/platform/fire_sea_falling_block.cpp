enum d_a_obj_km2_fall_block_AssetId {
    ASSET_KM2_KUZURE_BMD = 0x0661,
    ASSET_KM2_KUZURE_KCL = 0x0662
};

#include "game/actors/platform/fire_sea_falling_block.h"
#include "engine/file/shared_file_ref.h"

#include "engine/file/resource_spec.h"

extern ModelFile gKm2KuzureModelFile;
extern ClsnFile gKm2KuzureCollisionFile;
extern CLPS_Block sObjKm2FallBlockClps;

ResourceDescriptor sKm2FallBlockResources = {
    &gKm2KuzureModelFile,
    &gKm2KuzureCollisionFile,
    &sObjKm2FallBlockClps,
};

daObjKm2_Fall_Block_c *daObjKm2_Fall_Block_c_classInit() {
    return new daObjKm2_Fall_Block_c();
}

s32 daObjKm2_Fall_Block_c::InitResources() {
    return InitResourcesFrom(&sKm2FallBlockResources);
}

s32 daObjKm2_Fall_Block_c::CleanupResources() {
    return CleanupResourcesFrom(&sKm2FallBlockResources);
}

ModelFile gKm2KuzureModelFile(ASSET_KM2_KUZURE_BMD);
ClsnFile gKm2KuzureCollisionFile(ASSET_KM2_KUZURE_KCL);

u8 sKm2FallBlockBssTail[0x10];
