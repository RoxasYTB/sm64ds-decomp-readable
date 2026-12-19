enum d_a_obj_th_fall_block_AssetId { ASSET_TH_DOWN_B_BMD = 0x06b9, ASSET_TH_DOWN_B_KCL = 0x06ba };

#include "engine/collision/surface_params.h"
#include "game/actors/platform/mansion_falling_block.h"
#include "engine/file/shared_file_ref.h"

#include "engine/file/resource_spec.h"

extern ResourceDescriptor sThFallBlockResources;

daObjTh_Fall_Block_c *daObjTh_Fall_Block_c_classInit() {
    return new daObjTh_Fall_Block_c();
}

s32 daObjTh_Fall_Block_c::InitResources() {
    return InitResourcesFrom(&sThFallBlockResources);
}

s32 daObjTh_Fall_Block_c::CleanupResources() {
    return CleanupResourcesFrom(&sThFallBlockResources);
}

ModelFile gThDownBModelFile(ASSET_TH_DOWN_B_BMD);
ClsnFile gThDownBCollisionFile(ASSET_TH_DOWN_B_KCL);
CLPS_Block sThFallBlockClpsBlock = {
    CLPS_TAG,
    CLPS_ENTRY_STRIDE,
    0x0001,
    {{CLPS_W0(0, 0, 4, CLPS_NO_VIEW, 0, 0), CLPS_NO_PATH}, CLPS_UNUSED_ENTRY, CLPS_UNUSED_ENTRY},
};
CLPS_Block sCasketClpsBlock = {
    CLPS_TAG,
    CLPS_ENTRY_STRIDE,
    0x0001,
    {{CLPS_W0(0, 0, 0, CLPS_NO_VIEW, 0, CLPS_CAMERA_PASS_THROUGH), CLPS_NO_PATH}, CLPS_UNUSED_ENTRY, CLPS_UNUSED_ENTRY},
};
ResourceDescriptor sThFallBlockResources = {
    &gThDownBModelFile,
    &gThDownBCollisionFile,
    &sThFallBlockClpsBlock,
};
