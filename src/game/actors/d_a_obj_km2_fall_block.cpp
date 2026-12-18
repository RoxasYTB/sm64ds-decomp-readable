//cpp
/**
 * daKpa_c in the Fire Sea's falling block.
 *
 * No fields. InitResources / CleanupResources hand this overlay's
 * model and collision files to daObjFallBlock_c's shared ov098
 * helpers.
 *
 * daObjKm2_Fall_Block_c_classInit is reconstructed (RTTI
 * daObjKm2_Fall_Block_c, KM2_KUZURE registry). Retail does not store
 * that spelling.
 *
 * InitResourcesFrom loads slot 0 with dExtSimpleModel_c::LoadFile,
 * slot 1 with dBgW_Kc::LoadFile, slot 2 as CLPS into SetFile. The
 * CLPS_Block is still data_ov045_*. g_profile_KM2_KUZURE lives outside
 * this TU (S14).
 */

/* Runtime asset handles resolved through the overlay 0 file table. */
enum d_a_obj_km2_fall_block_AssetId {
    ASSET_KM2_KUZURE_BMD = 0x0661,
    ASSET_KM2_KUZURE_KCL = 0x0662
};

#include "daObjKm2_Fall_Block_c.h"
#include "SharedFilePtr.h"

#include "ResourceDescriptor.h"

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

/* Retail construction order: model 1633, then collision 1634.
 * mwcc emits __sinit_d_a_obj_km2_fall_block.cpp. */
ModelFile gKm2KuzureModelFile(ASSET_KM2_KUZURE_BMD);
ClsnFile gKm2KuzureCollisionFile(ASSET_KM2_KUZURE_KCL);

/* ROM picture of the unclaimed run. Interior labels stay in symbols.txt. */
u8 sKm2FallBlockBssTail[0x10];
