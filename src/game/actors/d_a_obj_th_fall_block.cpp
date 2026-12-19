//cpp
/**
 * Big Boo's Haunt falling block.
 *
 * No fields. InitResources / CleanupResources hand this overlay's
 * model and collision files to daObjFallBlock_c's shared ov098
 * helpers.
 * InitResourcesFrom loads slot 0 with dExtSimpleModel_c::LoadFile, slot 1
 * with dBgW_Kc::LoadFile, slot 2 as CLPS into SetFile. ov063 sinit
 * constructs those SharedFilePtrs as file IDs 1721 / 1722.
 *
 * daObjTh_Fall_Block_c_classInit is reconstructed (RTTI
 * daObjTh_Fall_Block_c, TH_DOWN_B registry). Retail does not store
 * that spelling.
 *
 * This TU defines the resource descriptor sThFallBlockResources, the
 * CLPS_Block it points at, and sCasketClpsBlock, which sits in this
 * file's data run although only daObjCasket_c uses it. g_profile_TH_DOWN_B
 * lives outside this TU (S14).
 */

/* Runtime asset handles resolved through the overlay 0 file table. */
enum d_a_obj_th_fall_block_AssetId { ASSET_TH_DOWN_B_BMD = 0x06b9, ASSET_TH_DOWN_B_KCL = 0x06ba };

#include "CLPS.h"
#include "daObjTh_Fall_Block_c.h"
#include "SharedFilePtr.h"

#include "ResourceDescriptor.h"

/* CLPS.h forward-declares the block; this overlay's copy is the same plain
   8-word layout. */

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

/* The retail initializer constructs the model first, then the collision
 * file. */
ModelFile gThDownBModelFile(ASSET_TH_DOWN_B_BMD);    /* model */
ClsnFile gThDownBCollisionFile(ASSET_TH_DOWN_B_KCL); /* collision */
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
