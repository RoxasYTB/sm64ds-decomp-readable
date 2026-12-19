enum d_a_obj_bk_fall_block_AssetId { ASSET_BK_DOWN_B_BMD = 0x058f, ASSET_BK_DOWN_B_KCL = 0x0590 };

#include "game/actors/platform/fortress_fall_block.h"
#include "engine/file/shared_file_ref.h"

#include "engine/file/resource_spec.h"

extern ResourceDescriptor sBkFallBlockResources;

daObjBk_Fall_Block_c *daObjBk_Fall_Block_c_classInit() {
    return new daObjBk_Fall_Block_c();
}

s32 daObjBk_Fall_Block_c::InitResources() {
    return InitResourcesFrom(&sBkFallBlockResources);
}

s32 daObjBk_Fall_Block_c::CleanupResources() {
    return CleanupResourcesFrom(&sBkFallBlockResources);
}

ModelFile gBkDownBModelFile(ASSET_BK_DOWN_B_BMD);
ClsnFile gBkDownBCollisionFile(ASSET_BK_DOWN_B_KCL);

extern struct CLPS_Block sObjBkFallBlockClps;

ResourceDescriptor sBkFallBlockResources = {
    &gBkDownBModelFile,
    &gBkDownBCollisionFile,
    &sObjBkFallBlockClps,
};

extern "C" {
u32 sBkFallBlockBssTail[1];
}
