//cpp
/**
 * Lethal Lava Land falling block (FL_KUZURE).
 *
 * No fields. InitResources / CleanupResources hand this overlay's
 * model, KCL, and CLPS to the shared ov098 helpers.
 * InitResourcesFrom loads the model with dExtSimpleModel_c::LoadFile,
 * the KCL with dBgW_Kc::LoadFile, and the CLPS into SetFile. The ov022
 * sinit constructs those SharedFilePtrs as file IDs 1529 and 1530.
 *
 * daObjFl_Fall_Block_c_classInit is reconstructed (RTTI
 * daObjFl_Fall_Block_c, FL_KUZURE registry). Retail does not store
 * that spelling.
 *
 */
/* CleanupResources is a call to CleanupResourcesFrom. Retail
 * daObjFl_Fall_Block_c::CleanupResources is 0x14 bytes and only loads that symbol plus
 * sFlFallBlockResources. The callee calls dBgW::IsEnabled and
 * dBgW::Disable on mMeshCollider, then SharedFilePtr::Release on the
 * model and KCL slots. Those three calls are the body in ov098, not
 * this leaf. sFlFallBlockResources is overlay .data this TU does not own.
 * It points at gFlKuzureModelFile (model), gFlKuzureCollisionFile (KCL)
 * and sFlFallBlockClpsBlock (CLPS). g_profile_FL_KUZURE lives outside
 * this TU.
 */

#include "SpawnInfo.h"
#include "daObjFl_Fall_Block_c.h"
#include "SharedFilePtr.h"

struct CLPS_Block;

#include "ResourceDescriptor.h"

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

/* Static-init globals (was the handwritten __sinit_ov022_02112fe4 shard).
 * Definition order is the retail initializer's construction order: the
 * model handle (file 0x5f9), then the collision handle (file 0x5fa). */
/* Runtime asset handles resolved through the overlay 0 file table. */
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
